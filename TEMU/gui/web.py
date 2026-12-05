import argparse
import base64
import binascii
import http.server
import json
import resource
import shutil
import subprocess
import tempfile
import threading
import time
import webbrowser
from pathlib import Path
from urllib.parse import urlsplit


GUI_DIR = Path(__file__).resolve().parent
SESSION_ROOT = GUI_DIR.parent.parent / "artifacts" / "temu" / "web"
MAX_IMAGE_SIZE = 0x10000
MAX_BODY_SIZE = 2 * ((MAX_IMAGE_SIZE + 2) // 3) * 4 + 4096
STATIC_FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/gui.css": ("gui.css", "text/css; charset=utf-8"),
    "/gui.js": ("gui.js", "text/javascript; charset=utf-8"),
    "/voxel-island.png": ("voxel-island.png", "image/png"),
    "/voxel-ground.png": ("voxel-ground.png", "image/png"),
}


class RequestError(Exception):
    def __init__(self, status, message):
        super().__init__(message)
        self.status = status


class WorkerExited(Exception):
    pass


class Worker:
    def __init__(self, executable, directory):
        self.directory = directory
        with (directory / "worker.log").open("a", encoding="utf-8") as log:
            self.process = subprocess.Popen(
                [str(executable), "--web-worker"], cwd=directory,
                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log,
                text=True, encoding="utf-8",
            )

    def request(self, command):
        try:
            self.process.stdin.write(command + "\n")
            self.process.stdin.flush()
            line = self.process.stdout.readline()
        except OSError as error:
            raise WorkerExited() from error
        if not line:
            raise WorkerExited()
        try:
            result = json.loads(line)
        except ValueError as error:
            raise WorkerExited() from error
        if "error" in result:
            raise RequestError(400, result["error"])
        return result

    def close(self):
        try:
            self.process.stdin.close()
        except OSError:
            pass
        try:
            self.process.wait(timeout=2)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()
        self.process.stdout.close()


class Emulator:
    def __init__(self, executable):
        self.executable = executable
        self.condition = threading.Condition()
        self.worker = None
        self.name = None
        self.snapshot = {"status": "idle"}
        self.revision = 0
        self.running = False
        self.paused = False
        self.closed = False
        self.run_thread = threading.Thread(target=self.run_loop, daemon=True)
        self.run_thread.start()

    def state(self):
        with self.condition:
            return self.state_locked()

    def state_locked(self):
        state = dict(self.snapshot, name=self.name, revision=self.revision)
        if self.running:
            state["status"] = "running"
        elif self.paused and state["status"] == "ready":
            state["status"] = "paused"
        return state

    def install_snapshot(self, snapshot):
        self.snapshot = snapshot
        self.revision += 1

    def load(self, name, instructions, data):
        with self.condition:
            directory = Path(tempfile.mkdtemp(prefix="session-", dir=SESSION_ROOT))
            (directory / "inst.bin").write_bytes(instructions)
            (directory / "data.bin").write_bytes(data)
            worker, snapshot = self.start_worker(directory)
            if self.worker is not None:
                self.worker.close()
            self.worker = worker
            self.name = name
            self.running = self.paused = False
            self.install_snapshot(snapshot)
            return self.state_locked()

    def start_worker(self, directory):
        worker = Worker(self.executable, directory)
        try:
            return worker, worker.request("state")
        except WorkerExited as error:
            worker.close()
            raise RequestError(422, "TEMU could not load the images. See worker.log.") from error

    def require_worker(self):
        if self.worker is None:
            raise RequestError(409, "Load inst.bin and data.bin first.")
        return self.worker

    def exchange(self, command):
        worker = self.require_worker()
        try:
            return worker.request(command)
        except WorkerExited as error:
            self.running = self.paused = False
            self.install_snapshot(dict(
                self.snapshot, status="error",
                error="TEMU execution stopped unexpectedly. Reset the simulator to continue.",
            ))
            raise RequestError(422, self.snapshot["error"]) from error

    def query(self, command, updates=False):
        with self.condition:
            if self.snapshot["status"] == "error":
                raise RequestError(409, "Reset the simulator first.")
            result = self.exchange(command)
            if updates:
                self.install_snapshot(result)
                return self.state_locked()
            return result

    def step(self):
        with self.condition:
            self.require_worker()
            if self.running or self.snapshot["status"] in ("ended", "error"):
                raise RequestError(409, "The simulator cannot step in its current state.")
            self.paused = False
            self.install_snapshot(self.exchange("execute 1"))
            return self.state_locked()

    def run(self):
        with self.condition:
            self.require_worker()
            if self.snapshot["status"] in ("ended", "error"):
                raise RequestError(409, "Reset the simulator first.")
            if not self.running:
                self.paused = False
                self.running = True
                self.revision += 1
                self.condition.notify()
            return self.state_locked()

    def pause(self):
        with self.condition:
            if self.running:
                self.running = False
                self.paused = True
                self.revision += 1
            return self.state_locked()

    def reset(self):
        with self.condition:
            worker = self.require_worker()
            self.running = self.paused = False
            if self.snapshot["status"] == "error":
                replacement, snapshot = self.start_worker(worker.directory)
                worker.close()
                self.worker = replacement
            else:
                snapshot = self.exchange("reset")
            self.install_snapshot(snapshot)
            return self.state_locked()

    def run_loop(self):
        while True:
            with self.condition:
                self.condition.wait_for(lambda: self.running or self.closed)
                if self.closed:
                    return
                try:
                    snapshot = self.exchange("execute 128")
                except RequestError:
                    self.running = False
                else:
                    self.install_snapshot(snapshot)
                    if snapshot["status"] != "ready":
                        self.running = False
            time.sleep(0.004)

    def close(self):
        with self.condition:
            self.closed = True
            self.running = False
            self.condition.notify_all()
            if self.worker is not None:
                self.worker.close()
        self.run_thread.join()


def field_text(body, field, maximum):
    value = body.get(field)
    if isinstance(value, str) and len(value) <= maximum and value.strip():
        try:
            value.encode("utf-8")
        except UnicodeEncodeError:
            pass
        else:
            if not any(ch in value for ch in "\0\r\n"):
                return value.strip()
    raise RequestError(400, f"Invalid {field}.")


def image_bytes(body, field):
    try:
        image = base64.b64decode(body[field], validate=True)
    except (KeyError, TypeError, ValueError, binascii.Error) as error:
        raise RequestError(400, f"Invalid {field} image.") from error
    if len(image) > MAX_IMAGE_SIZE:
        raise RequestError(400, f"The {field} image exceeds 64 KiB.")
    return image


class WebRequest(http.server.BaseHTTPRequestHandler):
    def log_request(self, code="-", size="-"):
        if code != 200 or self.command != "GET" or self.path != "/api/state":
            super().log_request(code, size)

    def send_bytes(self, content, content_type, status=200):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(content)

    def send_json(self, content, status=200):
        self.send_bytes(json.dumps(content).encode("utf-8"), "application/json", status)

    def check_host(self):
        host = self.headers.get("Host", "").lower()
        port = self.server.server_port
        hosts = {f"127.0.0.1:{port}", f"localhost:{port}"}
        if port == 80:
            hosts.update(("127.0.0.1", "localhost"))
        if host not in hosts:
            raise RequestError(403, "Use the local TEMU address.")
        origin = self.headers.get("Origin")
        if origin and origin != f"http://{host}":
            raise RequestError(403, "Use the TEMU page from the same local address.")

    def send_trace(self):
        emulator = self.server.emulator
        with emulator.condition:
            directory = emulator.require_worker().directory
            path = directory / "golden_trace.txt"
            with path.open("rb") as source:
                self.send_response(200)
                self.send_header("Content-Type", "text/plain; charset=utf-8")
                self.send_header("Content-Length", str(path.stat().st_size))
                self.send_header("Content-Disposition", 'attachment; filename="golden_trace.txt"')
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                shutil.copyfileobj(source, self.wfile)

    def do_GET(self):
        try:
            self.check_host()
            path = urlsplit(self.path).path
            if path in ("/voxel", "/voxel/"):
                self.send_response(302)
                self.send_header("Location", "/")
                self.end_headers()
            elif path in STATIC_FILES:
                filename, content_type = STATIC_FILES[path]
                self.send_bytes((GUI_DIR / filename).read_bytes(), content_type)
            elif path == "/api/state":
                self.send_json(self.server.emulator.state())
            elif path == "/api/trace":
                self.send_trace()
            else:
                raise RequestError(404, "Page not found.")
        except RequestError as error:
            self.send_json({"error": str(error)}, error.status)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def request_body(self):
        if self.headers.get_content_type() != "application/json":
            raise RequestError(415, "Send an application/json request.")
        try:
            length = int(self.headers["Content-Length"])
        except (TypeError, ValueError) as error:
            raise RequestError(400, "Invalid request length.") from error
        if length < 0 or length > MAX_BODY_SIZE:
            raise RequestError(413, "Request is too large.")
        try:
            body = json.loads(self.rfile.read(length))
        except (UnicodeError, ValueError) as error:
            raise RequestError(400, "Invalid JSON request.") from error
        if not isinstance(body, dict):
            raise RequestError(400, "Expected a JSON object.")
        return body

    def dispatch(self, path, body):
        emulator = self.server.emulator
        if path == "/api/load":
            instructions = image_bytes(body, "instructions")
            data = image_bytes(body, "data")
            if not instructions or len(instructions) % 4:
                raise RequestError(400, "inst.bin must contain complete 4-byte instructions.")
            return emulator.load(field_text(body, "name", 160), instructions, data)
        actions = {
            "/api/run": emulator.run, "/api/pause": emulator.pause,
            "/api/step": emulator.step, "/api/reset": emulator.reset,
        }
        if path in actions:
            return actions[path]()
        queries = {
            "/api/expression": ("expression", False),
            "/api/memory": ("memory", True),
            "/api/watchpoints": ("watch", True),
        }
        if path in queries:
            command, updates = queries[path]
            return emulator.query(f"{command} {field_text(body, 'expression', 512)}", updates)
        if path == "/api/watchpoints/delete":
            identifier = body.get("id")
            if type(identifier) is not int or not 0 <= identifier <= 0xffffffff:
                raise RequestError(400, "Invalid watchpoint number.")
            return emulator.query(f"delete {identifier}", updates=True)
        raise RequestError(404, "Action not found.")

    def do_POST(self):
        try:
            self.check_host()
            self.send_json(self.dispatch(urlsplit(self.path).path, self.request_body()))
        except RequestError as error:
            self.send_json({"error": str(error)}, error.status)
        except (BrokenPipeError, ConnectionResetError):
            pass
        except OSError:
            self.send_json({"error": "Could not access the local TEMU session files."}, 500)


def open_browser(url):
    explorer = shutil.which("explorer.exe")
    if explorer:
        subprocess.Popen([explorer, url], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    else:
        webbrowser.open(url)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--temu", type=Path, required=True)
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--open", action="store_true")
    options = parser.parse_args()
    if not options.temu.is_file():
        parser.error("Build TEMU before starting the web server.")
    if not 0 <= options.port <= 65535:
        parser.error("Port must be between 0 and 65535.")

    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    SESSION_ROOT.mkdir(parents=True, exist_ok=True)
    with http.server.ThreadingHTTPServer(("127.0.0.1", options.port), WebRequest) as server:
        server.emulator = Emulator(options.temu.resolve())
        try:
            url = f"http://127.0.0.1:{server.server_port}/"
            print(f"TEMU Web: {url}", flush=True)
            if options.open:
                try:
                    open_browser(url)
                except OSError:
                    print("Open the address above in your browser.", flush=True)
            server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            server.emulator.close()


if __name__ == "__main__":
    main()
