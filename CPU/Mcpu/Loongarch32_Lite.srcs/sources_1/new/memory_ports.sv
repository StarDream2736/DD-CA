module memory_ports #(parameter bit RAM_ALIAS = 1'b0) (
    input wire clk,
    input wire [31:0] iaddr,
    output wire [31:0] inst,
    input wire data_req, data_write, data_byte,
    input wire [31:0] data_addr, data_wdata,
    output wire rom_read, ram_select,
    output wire [31:0] ram_word, read_word
);
    function automatic [31:0] swap_bytes(input [31:0] value);
        swap_bytes = {value[7:0], value[15:8], value[23:16], value[31:24]};
    endfunction

    wire aligned = data_byte || data_addr[1:0] == 0;
    wire ram_window = data_addr[31:16] == 16'h8001 ||
                      (RAM_ALIAS && data_addr[31:16] == 16'h8040);
    assign ram_select = data_req && aligned && ram_window;
    assign rom_read = data_req && aligned && !data_write && data_addr[31:16] == 16'h8000;

    wire [31:0] rom_raw;
    inst_rom inst_rom0 (
        .a(rom_read ? data_addr[15:2] : iaddr[15:2]), .spo(rom_raw)
    );
    assign inst = iaddr[31:16] == 16'h8000 && !rom_read ? rom_raw : 32'b0;
    assign read_word = rom_read ? swap_bytes(rom_raw) : ram_select ? ram_word : 32'b0;

    wire [31:0] ram_raw;
    assign ram_word = swap_bytes(ram_raw);
    logic [31:0] write_word;
    always_comb begin
        write_word = data_wdata;
        if (data_byte) begin
            write_word = ram_word;
            write_word[data_addr[1:0]*8 +: 8] = data_wdata[7:0];
        end
    end

    data_ram data_ram0 (
        .clk(clk), .a(data_addr[15:2]), .we(ram_select && data_write),
        .d(swap_bytes(write_word)), .spo(ram_raw)
    );
endmodule
