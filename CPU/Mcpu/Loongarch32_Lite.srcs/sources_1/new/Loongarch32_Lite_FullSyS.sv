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
    

    
    wire rom_read, ram_select;
    wire [31:0] ram_word;
    wire data_req, data_write, data_byte;
    wire [31:0] data_addr, data_wdata, data_rdata;
    logic [31:0] iaddr;
    logic [31:0] inst;
    
    Loongarch32_Lite #(.DYNAMIC_PREDICTION(DYNAMIC_PREDICTION)) Loongarch32_Lite0(
        .cpu_clk_50M(cpu_clk),
        .cpu_rst_n(cpu_rst_n),
        
        .data_req(data_req), .data_write(data_write), .data_byte(data_byte),
        .data_addr(data_addr), .data_wdata(data_wdata), .data_rdata(data_rdata),
        .fetch_blocked(rom_read), .iaddr(iaddr),
        .inst(inst),
        
        .debug_wb_pc(debug_wb_pc),
        .debug_wb_rf_wen(debug_wb_rf_wen),
        .debug_wb_rf_wnum(debug_wb_rf_wnum),
        .debug_wb_rf_wdata(debug_wb_rf_wdata)
    );

    memory_ports memory0 (
        .clk(cpu_clk), .iaddr(iaddr), .inst(inst),
        .data_req(data_req), .data_write(data_write), .data_byte(data_byte),
        .data_addr(data_addr), .data_wdata(data_wdata),
        .rom_read(rom_read), .ram_select(ram_select),
        .ram_word(ram_word), .read_word(data_rdata)
    );
endmodule
