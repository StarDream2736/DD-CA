`include "defines.v"

module id_stage(
    output wire [31:0] id_offset,

    // 从取指阶段获得的PC值
    input  wire [`INST_ADDR_BUS]    id_pc_i,
    input  wire [`INST_ADDR_BUS]    id_debug_wb_pc,  // 供调试使用的PC值，上板测试时务必删除该信号
    
    // 从指令存储器读出的指令字
    input  wire [`INST_BUS     ]    id_inst_i,
    
    // 从通用寄存器堆读出的数据 
    input  wire [`REG_BUS      ]    rd1,
    input  wire [`REG_BUS      ]    rd2,         
    
    // 送至执行阶段的译码信息
    output logic [`ALUTYPE_BUS  ]    id_alutype_o,
    output logic [`ALUOP_BUS    ]    id_aluop_o,
    output wire [`REG_ADDR_BUS ]    id_wa_o,
    output wire                     id_wreg_o,

    // 送至执行阶段的源操作数1、源操作数2
    output wire [`REG_BUS      ]    id_src1_o,
    output wire [`REG_BUS      ]    id_src2_o,
    
    // 送至读通用寄存器堆端口地址
    output wire [`REG_ADDR_BUS ]    ra1,
    output wire [`REG_ADDR_BUS ]    ra2,
    
    output       [`INST_ADDR_BUS] 	debug_wb_pc  // 供调试使用的PC值，上板测试时务必删除该信号
    );
    
    // 根据小端模式组织指令字
    wire [`INST_BUS     ]    inst;
    assign inst = {id_inst_i[7:0], id_inst_i[15:8], id_inst_i[23:16], id_inst_i[31:24]};
    
    // 提取指令字中各个字段的信息
    wire [4:0] rd = inst[4:0];
    wire [4:0] rj = inst[9:5];
    wire [4:0] rk = inst[14:10];
    wire [11:0] imm12 = inst[21:10];
    wire [31:0] upper = {inst[24:5], 12'b0};

    always_comb begin
        id_aluop_o = 0;
        id_alutype_o = `NOP;
        case (1'b1)
            inst[31:15] == 17'h20: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_ADD_W};
            inst[31:15] == 17'h24: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_SLT};
            inst[31:15] == 17'h25: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_SLTU};
            inst[31:15] == 17'h2a: {id_alutype_o, id_aluop_o} = {`LOGIC, `LoongArch32_OR};
            inst[31:15] == 17'h2b: {id_alutype_o, id_aluop_o} = {`LOGIC, `LoongArch32_XOR};
            inst[31:15] == 17'h2e: {id_alutype_o, id_aluop_o} = {`SHIFT, `LoongArch32_SLL};
            inst[31:15] == 17'h30: {id_alutype_o, id_aluop_o} = {`SHIFT, `LoongArch32_SRA_W};
            inst[31:15] == 17'h91: {id_alutype_o, id_aluop_o} = {`SHIFT, `LoongArch32_SRAI_W};
            inst[31:15] == 17'h2f: {id_alutype_o, id_aluop_o} = {`SHIFT, `LoongArch32_SRL_W};
            inst[31:22] == 10'h08: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_SLTI};
            inst[31:22] == 10'h09: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_SLTUI};
            inst[31:22] == 10'h0a: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_ADDI_W};
            inst[31:22] == 10'h0d: {id_alutype_o, id_aluop_o} = {`LOGIC, `LoongArch32_ANDI};
            inst[31:22] == 10'h0e: {id_alutype_o, id_aluop_o} = {`LOGIC, `LoongArch32_ORI};
            inst[31:22] == 10'h0a0: {id_alutype_o, id_aluop_o} = {`LOAD, `LoongArch32_LD_B};
            inst[31:22] == 10'h0a2: {id_alutype_o, id_aluop_o} = {`LOAD, `LoongArch32_LD_W};
            inst[31:22] == 10'h0a4: {id_alutype_o, id_aluop_o} = {`STORE, `LoongArch32_ST_B};
            inst[31:22] == 10'h0a6: {id_alutype_o, id_aluop_o} = {`STORE, `LoongArch32_ST_W};
            inst[31:25] == 7'h0a: {id_alutype_o, id_aluop_o} = {`MOVE, `LoongArch32_LU12I_W};
            inst[31:25] == 7'h0e: {id_alutype_o, id_aluop_o} = {`ARITH, `LoongArch32_PCADDU12I};
            inst[31:26] == 6'h16: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BEQ};
            inst[31:26] == 6'h17: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BNE};
            inst[31:26] == 6'h18: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BLT};
            inst[31:26] == 6'h19: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BGE};
            inst[31:26] == 6'h1b: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BGEU};
            inst[31:26] == 6'h1a: {id_alutype_o, id_aluop_o} = {`BRANCH, `LoongArch32_BLTU};
            default: ;
        endcase
    end

    wire use_upper = id_aluop_o == `LoongArch32_LU12I_W || id_aluop_o == `LoongArch32_PCADDU12I;
    wire use_shift_imm = id_aluop_o == `LoongArch32_SRAI_W;
    wire use_signed = id_aluop_o == `LoongArch32_ADDI_W ||
                      id_aluop_o == `LoongArch32_SLTI || id_aluop_o == `LoongArch32_SLTUI;
    wire use_unsigned = id_aluop_o == `LoongArch32_ANDI || id_aluop_o == `LoongArch32_ORI;

    wire read_rd = id_alutype_o == `STORE || id_alutype_o == `BRANCH;
    assign id_offset = id_alutype_o == `BRANCH ? {{14{inst[25]}}, inst[25:10], 2'b00} :
                                               {{20{imm12[11]}}, imm12};
    assign id_wreg_o = id_alutype_o != `NOP && !read_rd;
    assign id_wa_o = rd;
    assign ra1 = use_upper ? `REG_NOP : rj;
    assign ra2 = read_rd ? rd :
                 (use_upper || use_signed || use_unsigned || use_shift_imm || id_alutype_o == `LOAD) ? `REG_NOP : rk;
    assign id_src1_o = id_aluop_o == `LoongArch32_PCADDU12I ? id_pc_i : rd1;
    assign id_src2_o = use_upper ? upper :
                       use_signed ? {{20{imm12[11]}}, imm12} :
                       use_unsigned ? {20'b0, imm12} :
                       use_shift_imm ? {27'b0, rk} : rd2;
    assign debug_wb_pc = id_debug_wb_pc;
endmodule
