`include "defines.v"

module idexe_reg (
    input wire [31:0] id_predicted_pc,
    output reg [31:0] exe_predicted_pc,
    input wire [31:0] id_offset,
    output reg [31:0] exe_offset,
    input wire id_valid,
    output reg exe_valid,
    input wire [`REG_ADDR_BUS] id_ra1,
    output reg [`REG_ADDR_BUS] exe_ra1,
    input wire [`REG_ADDR_BUS] id_ra2,
    output reg [`REG_ADDR_BUS] exe_ra2,
    input  wire 				  cpu_clk_50M,
    input  wire 				  cpu_rst_n,

    // 来自译码阶段的信息
    input  wire [`ALUTYPE_BUS  ]  id_alutype,
    input  wire [`ALUOP_BUS    ]  id_aluop,
    input  wire [`REG_BUS      ]  id_src1,
    input  wire [`REG_BUS      ]  id_src2,
    input  wire [`REG_ADDR_BUS ]  id_wa,
    input  wire                   id_wreg,
    input  wire [`INST_ADDR_BUS]  id_debug_wb_pc, // 供调试使用的PC值，上板测试时务必删除该信号
    
    // 送至执行阶段的信息
    output reg  [`ALUTYPE_BUS  ]  exe_alutype,
    output reg  [`ALUOP_BUS    ]  exe_aluop,
    output reg  [`REG_BUS      ]  exe_src1,
    output reg  [`REG_BUS      ]  exe_src2,
    output reg  [`REG_ADDR_BUS ]  exe_wa,
    output reg                    exe_wreg,
    output reg  [`INST_ADDR_BUS]  exe_debug_wb_pc  // 供调试使用的PC值，上板测试时务必删除该信号
    );

    always @(posedge cpu_clk_50M) begin
        // 复位的时候将送至执行阶段的信息清0
        if (cpu_rst_n == `RST_ENABLE) begin
            exe_valid <= 1'b0;
            exe_predicted_pc <= 0;
            exe_offset <= 0;
            exe_ra1 <= `REG_NOP;
            exe_ra2 <= `REG_NOP;
            exe_alutype 	   <= `NOP;
            exe_aluop 		   <= `LoongArch32_SLL;
            exe_src1 		   <= `ZERO_WORD;
            exe_src2 		   <= `ZERO_WORD;
            exe_wa 			   <= `REG_NOP;
            exe_wreg    	   <= `WRITE_DISABLE;
            exe_debug_wb_pc    <= `PC_INIT;   // 上板测试时务必删除该语句
        end
        // 将来自译码阶段的信息寄存并送至执行阶段
        else begin
            exe_valid <= id_valid;
            exe_predicted_pc <= id_predicted_pc;
            exe_offset <= id_offset;
            exe_ra1 <= id_ra1;
            exe_ra2 <= id_ra2;
            exe_alutype 	   <= id_alutype;
            exe_aluop 		   <= id_aluop;
            exe_src1 		   <= id_src1;
            exe_src2 		   <= id_src2;
            exe_wa 			   <= id_wa;
            exe_wreg		   <= id_wreg;
            exe_debug_wb_pc    <= id_debug_wb_pc;   // 上板测试时务必删除该语句
        end
    end

endmodule