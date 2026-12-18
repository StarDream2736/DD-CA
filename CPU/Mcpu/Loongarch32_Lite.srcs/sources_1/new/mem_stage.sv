`include "defines.v"

module mem_stage (
    input wire mem_valid,
    input wire [31:0] data_rdata,
    output wire data_req,
    output wire data_write,
    output wire data_byte,
    output wire [31:0] data_addr,

    // 从执行阶段获得的信息
    input  wire [`ALUOP_BUS     ]       mem_aluop_i,
    input  wire [`REG_ADDR_BUS  ]       mem_wa_i,
    input  wire                         mem_wreg_i,
    input  wire [`REG_BUS       ]       mem_wd_i,
    input  wire [`INST_ADDR_BUS]        mem_debug_wb_pc,  // 供调试使用的PC值，上板测试时务必删除该信号
    
    // 送至写回阶段的信息
    output wire [`REG_ADDR_BUS  ]       mem_wa_o,
    output wire                         mem_wreg_o,
    output wire [`REG_BUS       ]       mem_dreg_o,
    
    output wire [`INST_ADDR_BUS] 	    debug_wb_pc  // 供调试使用的PC值，上板测试时务必删除该信号
    );

    // 如果当前不是访存指令，则只需要把从执行阶段获得的信息直接输出
    assign mem_wa_o     = mem_wa_i;
    assign mem_wreg_o   = mem_wreg_i;
    wire load = mem_aluop_i == `LoongArch32_LD_B || mem_aluop_i == `LoongArch32_LD_W;
    wire store = mem_aluop_i == `LoongArch32_ST_B || mem_aluop_i == `LoongArch32_ST_W;
    wire [7:0] selected_byte = data_rdata[mem_wd_i[1:0]*8 +: 8];
    assign data_addr = mem_wd_i;
    assign data_req = mem_valid && (load || store);
    assign data_write = mem_valid && store;
    assign data_byte = mem_aluop_i == `LoongArch32_LD_B || mem_aluop_i == `LoongArch32_ST_B;
    assign mem_dreg_o = !load ? mem_wd_i :
                        data_byte ? {{24{selected_byte[7]}}, selected_byte} : data_rdata;
    
    assign debug_wb_pc = mem_debug_wb_pc;    // 上板测试时务必删除该语句 

endmodule