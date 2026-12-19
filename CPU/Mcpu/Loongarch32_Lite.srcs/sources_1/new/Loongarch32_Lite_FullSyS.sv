module Loongarch32_Lite_FullSyS #(parameter bit DYNAMIC_PREDICTION = 1'b1) (
    input sys_clk,
    input sys_rst_n
    );
    
    logic cpu_clk;
    logic cpu_rst_n;
    logic locked;
    
    // 时钟分频
    clkdiv clocking0 (
    // Clock out ports
    .clk_out(cpu_clk),     // output clk_out
    // Status and control signals
    .resetn(sys_rst_n), // input resetn
    .locked(locked),       // output locked
   // Clock in ports
    .clk_in(sys_clk ));      // input clk_in
    
    // 将locked信号转为后级电路的复位信号rst_n
    always_ff @(posedge cpu_clk or negedge locked) begin
        if(~locked) cpu_rst_n <= 1'b0;
        else        cpu_rst_n <= 1'b1;
    end
    
    wire [31:0] debug_wb_pc;       // 供调试使用的PC值，上板测试时务必删除该信号 
    wire        debug_wb_rf_wen;   // 供调试使用的PC值，上板测试时务必删除该信号 
    wire [ 4:0] debug_wb_rf_wnum;  // 供调试使用的PC值，上板测试时务必删除该信号 
    wire [31:0] debug_wb_rf_wdata;  // 供调试使用的PC值，上板测试时务必删除该信号 
    

    
    wire data_req, data_write, data_byte;
    wire [31:0] data_addr, data_wdata, data_rdata;
    logic [31:0] iaddr;
    logic [31:0] inst;
    
    Loongarch32_Lite #(.DYNAMIC_PREDICTION(DYNAMIC_PREDICTION)) Loongarch32_Lite0(
        .cpu_clk_50M(cpu_clk),
        .cpu_rst_n(cpu_rst_n),
        
        .data_req(data_req), .data_write(data_write), .data_byte(data_byte),
        .data_addr(data_addr), .data_wdata(data_wdata), .data_rdata(data_rdata),
        .iaddr(iaddr),
        .inst(inst),
        
        .debug_wb_pc(debug_wb_pc),
        .debug_wb_rf_wen(debug_wb_rf_wen),
        .debug_wb_rf_wnum(debug_wb_rf_wnum),
        .debug_wb_rf_wdata(debug_wb_rf_wdata)
    );
    
    inst_rom inst_rom0 (
      .a(iaddr[15:2]),      // input wire [13 : 0] a
      .spo(inst)  // output wire [31 : 0] spo
    );

    function automatic [31:0] swap_bytes(input [31:0] value);
        swap_bytes = {value[7:0], value[15:8], value[23:16], value[31:24]};
    endfunction

    wire ram_select = data_req && data_addr[31:16] == 16'h8001 &&
                      (data_byte || data_addr[1:0] == 0);
    wire [31:0] ram_raw;
    wire [31:0] ram_word = swap_bytes(ram_raw);
    logic [31:0] write_word;
    always_comb begin
        write_word = data_wdata;
        if (data_byte) begin
            write_word = ram_word;
            write_word[data_addr[1:0]*8 +: 8] = data_wdata[7:0];
        end
    end

    assign data_rdata = ram_select ? ram_word : 32'b0;
    data_ram data_ram0 (
        .clk(cpu_clk), .a(data_addr[15:2]), .we(ram_select && data_write),
        .d(swap_bytes(write_word)), .spo(ram_raw)
    );
endmodule
