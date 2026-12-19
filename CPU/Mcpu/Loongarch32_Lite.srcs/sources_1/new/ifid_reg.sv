`include "defines.v"

module ifid_reg (
    input wire [31:0] if_predicted_pc,
    output reg [31:0] id_predicted_pc,
    input wire stall,
    input wire flush,
    input wire if_valid,
    output reg id_valid,
	input  wire 						cpu_clk_50M,
	input  wire 						cpu_rst_n,

	// 来自取指阶段的信息  
	input  wire [`INST_ADDR_BUS]       if_pc,
	input  wire [`INST_ADDR_BUS]       if_debug_wb_pc, // 供调试使用的PC值，上板测试时务必删除该信号
	
	// 来自指令存储器的信息
	input  wire [`INST_BUS     ]       inst,  

	// 送至译码阶段的信息  
	output reg  [`INST_ADDR_BUS]        id_pc,
	output reg  [`INST_BUS     ]        id_inst,
    output reg  [`INST_ADDR_BUS] 	    id_debug_wb_pc  // 供调试使用的PC值，上板测试时务必删除该信号
	);

	always @(posedge cpu_clk_50M) begin
	    // 复位的时候将送至译码阶段的信息清0
		if (cpu_rst_n == `RST_ENABLE || flush) begin
            id_valid <= 1'b0;
            id_predicted_pc <= 0;
			id_pc 	<= `PC_INIT;
			id_debug_wb_pc <= `PC_INIT;   // 上板测试时务必删除该语句
			id_inst <= `ZERO_WORD;
		end
		// 将来自取指阶段的信息寄存并送至译码阶段
		else if (!stall) begin
            id_valid <= if_valid;
            id_predicted_pc <= if_predicted_pc;
    	    id_pc	<= if_pc;
            id_debug_wb_pc <= if_debug_wb_pc;   // 上板测试时务必删除该语句
            id_inst <= inst;
		end
	end

endmodule