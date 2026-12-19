`include "defines.v"

module if_stage #(parameter bit DYNAMIC_PREDICTION = 1'b1) (
    input wire update,
    input wire [31:0] branch_pc,
    input wire [31:0] branch_target,
    input wire taken,
    output wire [31:0] predicted_pc,
    input wire stall,
    input wire redirect,
    input wire [31:0] target,
    input 					       cpu_clk_50M,
    input 					       cpu_rst_n,
    
    output logic [`INST_ADDR_BUS]  pc,
    output 	     [`INST_ADDR_BUS]  iaddr,
    output       [`INST_ADDR_BUS]  debug_wb_pc // 供调试使用的PC值，上板测试时务必删除该信号
    );
  
    wire [31:0] sequential_pc = pc + 32'd4;
    generate
        if (DYNAMIC_PREDICTION) begin : predictor
            logic [15:0] valid;
            logic [25:0] tags [0:15];
            logic [31:0] targets [0:15];
            logic [1:0] counters [0:15];
            wire [3:0] lookup = pc[5:2];
            wire [3:0] index = branch_pc[5:2];
            wire hit = valid[lookup] && tags[lookup] == pc[31:6];
            wire [1:0] state = counters[index];
            assign predicted_pc = hit && counters[lookup][1] ? targets[lookup] : sequential_pc;

            always_ff @(posedge cpu_clk_50M) begin
                if (!cpu_rst_n) begin
                    valid <= 0;
                end else if (update) begin
                    valid[index] <= 1'b1;
                    tags[index] <= branch_pc[31:6];
                    targets[index] <= branch_target;
                    if (!valid[index] || tags[index] != branch_pc[31:6])
                        counters[index] <= taken ? 2'b10 : 2'b01;
                    else if (taken && state != 2'b11)
                        counters[index] <= state + 2'd1;
                    else if (!taken && state != 2'b00)
                        counters[index] <= state - 2'd1;
                end
            end
        end else begin : static_prediction
            assign predicted_pc = sequential_pc;
        end
    endgenerate

    always @(posedge cpu_clk_50M) begin
        if (~cpu_rst_n) begin
            pc <= `PC_INIT;                   // 复位时 PC 处于初始值
        end
        else if (redirect) begin
            pc <= target;
        end
        else if (!stall) begin
            pc <= predicted_pc;
        end
    end
    
    assign iaddr = (~cpu_rst_n) ? `PC_INIT : pc;    // 获得访问指令存储器的地址
    
    assign debug_wb_pc = pc;   // 上板测试时务必删除该语句
    
endmodule