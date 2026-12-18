`include "defines.v"

module exe_stage (
    input wire [31:0] exe_offset,
    output wire [31:0] branch_target,
    output logic taken,

    // 从译码阶段获得的信息
    input  wire [`ALUTYPE_BUS	] 	exe_alutype_i,
    input  wire [`ALUOP_BUS	    ] 	exe_aluop_i,
    input  wire [`REG_BUS 		] 	exe_src1_i,
    input  wire [`REG_BUS 		] 	exe_src2_i,
    input  wire [`REG_ADDR_BUS 	] 	exe_wa_i,
    input  wire 					exe_wreg_i,
    input  wire [`INST_ADDR_BUS]    exe_debug_wb_pc,  // 供调试使用的PC值，上板测试时务必删除该信号

    // 送至执行阶段的信息
    output wire [`ALUOP_BUS	    ] 	exe_aluop_o,
    output wire [`REG_ADDR_BUS 	] 	exe_wa_o,
    output wire 					exe_wreg_o,
    output logic [`REG_BUS 		] 	exe_wd_o,
    
    output wire [`INST_ADDR_BUS] 	debug_wb_pc  // 供调试使用的PC值，上板测试时务必删除该信号
    );

    // 直接传到下一阶段

    assign branch_target = exe_debug_wb_pc + exe_offset;
    always_comb begin
        case (exe_aluop_i)
            `LoongArch32_BEQ: taken = exe_src1_i == exe_src2_i;
            `LoongArch32_BNE: taken = exe_src1_i != exe_src2_i;
            `LoongArch32_BLT: taken = $signed(exe_src1_i) < $signed(exe_src2_i);
            `LoongArch32_BGE: taken = $signed(exe_src1_i) >= $signed(exe_src2_i);
            `LoongArch32_BGEU: taken = exe_src1_i >= exe_src2_i;
            `LoongArch32_BLTU: taken = exe_src1_i < exe_src2_i;
            default: taken = 0;
        endcase
    end

    assign exe_aluop_o = exe_aluop_i;
    assign exe_wa_o = exe_wa_i;
    assign exe_wreg_o = exe_wreg_i;
    assign debug_wb_pc = exe_debug_wb_pc;

    always_comb begin
        case (exe_aluop_i)
            `LoongArch32_ADD_W, `LoongArch32_ADDI_W,
            `LoongArch32_PCADDU12I: exe_wd_o = exe_src1_i + exe_src2_i;
            `LoongArch32_LU12I_W: exe_wd_o = exe_src2_i;
            `LoongArch32_OR, `LoongArch32_ORI: exe_wd_o = exe_src1_i | exe_src2_i;
            `LoongArch32_ANDI: exe_wd_o = exe_src1_i & exe_src2_i;
            `LoongArch32_XOR: exe_wd_o = exe_src1_i ^ exe_src2_i;
            `LoongArch32_SLL: exe_wd_o = exe_src1_i << exe_src2_i[4:0];
            `LoongArch32_SRA_W, `LoongArch32_SRAI_W: exe_wd_o = $signed(exe_src1_i) >>> exe_src2_i[4:0];
            `LoongArch32_SLT, `LoongArch32_SLTI: exe_wd_o = {31'b0, $signed(exe_src1_i) < $signed(exe_src2_i)};
            `LoongArch32_SLTU, `LoongArch32_SLTUI: exe_wd_o = {31'b0, exe_src1_i < exe_src2_i};
            `LoongArch32_SRL_W: exe_wd_o = exe_src1_i >> exe_src2_i[4:0];
            `LoongArch32_LD_W, `LoongArch32_LD_B,
            `LoongArch32_ST_W, `LoongArch32_ST_B: exe_wd_o = exe_src1_i + exe_offset;
            default: exe_wd_o = `ZERO_WORD;
        endcase
    end
endmodule
