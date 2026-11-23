/*********************************************************************************************************/
/* robbit(Two-wheeled Self Balancing Car Project) since 2025-10 Copyright(c) 2025 Archlab. Science Tokyo */
/* Released under the MIT license https://opensource.org/licenses/mit                                    */
/*********************************************************************************************************/

`include "config.vh"

module mmio_control (
    input  wire                        clk_i,
    input  wire                        rst_i,
    input  wire [1:0]                  button_i,
    input  wire  [31:0]                r_dmem_addr_i,
    input  wire                        dbus_we_i,
    input  wire [`DBUS_ADDR_WIDTH-1:0] dbus_addr_i,
    input  wire [`DBUS_DATA_WIDTH-1:0] dbus_wdata_i,
    output wire [31:0]                 w_mmio_data_o,
    inout  wire                        scl_io,
    inout  wire                        sda_io           // I2C Gyroscope sensor
);

//`ifdef SYNTHESIS    
    wire [31:0] w_MPU_ayax, w_MPU_gxaz, w_MPU_gzgy;
    mpu6050 mpu6050(clk_i, rst_i, w_MPU_ayax, w_MPU_gxaz, w_MPU_gzgy, scl_io, sda_io);
//`else
//    wire [31:0] w_MPU_ayax = {16'd100, 16'd100};
//    wire [31:0] w_MPU_gxaz = {16'd100, 16'd100};
//    wire [31:0] w_MPU_gzgy = {16'd100, 16'd100};
//`endif

    reg [31:0] r_MPU_ayax = 0;
    reg [31:0] r_MPU_gxaz = 0;
    reg [31:0] r_MPU_gzgy = 0;
    always@(posedge clk_i) begin
        r_MPU_ayax <= w_MPU_ayax;
        r_MPU_gxaz <= w_MPU_gxaz;
        r_MPU_gzgy <= w_MPU_gzgy;
    end

    reg [31:0] r_timer_cnt = 1;
    reg [31:0] r_timer = 0;
    always@(posedge clk_i) begin
        r_timer_cnt <= (r_timer_cnt==(`CLK_FREQ_MHZ*10)) ? 1 : r_timer_cnt + 1;
        if(r_timer_cnt==1) r_timer <= r_timer + 1;
    end

    // Button inputs are asynchronous to clk_i.  button_i is active-high:
    // drive a bit high while its corresponding button is pressed.
    //
    // 0x3000_0044: sticky press events (one bit per button)
    // 0x3000_0048: write-one-to-clear the corresponding event bits
    //
    // Keeping the press event until software acknowledges it means a short
    // press cannot be lost between control-loop iterations, and a long press
    // changes a parameter only once.
////check button pushing
    localparam integer BUTTON_DEBOUNCE_CYCLES = (`CLK_FREQ_MHZ * 20000); // 20 ms
    localparam integer BUTTON_DEBOUNCE_CNTW = $clog2(BUTTON_DEBOUNCE_CYCLES + 1);
    localparam integer BUTTON_CHORD_WINDOW_MS = 50;
    localparam integer BUTTON_CHORD_CYCLES = (`CLK_FREQ_MHZ * 1000 * BUTTON_CHORD_WINDOW_MS);
    localparam integer BUTTON_CHORD_CNTW = $clog2(BUTTON_CHORD_CYCLES + 1);
    localparam [1:0] BUTTON_IDLE = 2'd0,
                     BUTTON_COLLECT = 2'd1,
                     BUTTON_WAIT_RELEASE = 2'd2;

    reg [1:0] r_button_meta = 2'b00;
    reg [1:0] r_button_sync = 2'b00;
    reg [1:0] r_button_debounced = 2'b00;
    reg [1:0] r_button_debounced_d = 2'b00;
    reg [1:0] r_button_event = 2'b00;
    reg [BUTTON_DEBOUNCE_CNTW-1:0] r_button_cnt0 = 0;
    reg [BUTTON_DEBOUNCE_CNTW-1:0] r_button_cnt1 = 0;
    reg [1:0] r_button_state = BUTTON_IDLE;
    reg [1:0] r_button_first = 2'b00;
    reg [BUTTON_CHORD_CNTW-1:0] r_button_chord_cnt = 0;

    always @(posedge clk_i) begin
        if (rst_i) begin
            r_button_meta <= 2'b00;
            r_button_sync <= 2'b00;
            r_button_debounced <= 2'b00;
            r_button_debounced_d <= 2'b00;
            r_button_event <= 2'b00;
            r_button_cnt0 <= 0;
            r_button_cnt1 <= 0;
            r_button_state <= BUTTON_IDLE;
            r_button_first <= 2'b00;
            r_button_chord_cnt <= 0;
        end else begin
            r_button_meta <= button_i;
            r_button_sync <= r_button_meta;
            r_button_debounced_d <= r_button_debounced;

            if (dbus_we_i && dbus_addr_i == 32'h3000_0048) begin
                r_button_event <= r_button_event & ~dbus_wdata_i[1:0];
            end

            // Delay a single-button event to allow a slightly later second
            // press. A chord requires both debounced buttons to be down at
            // once; two non-overlapping presses must not be ORed together.
            // Publishing an event takes priority over a simultaneous ACK.
            case (r_button_state)
                BUTTON_IDLE: begin
                    if (r_button_event == 2'b00 &&
                        |(r_button_debounced & ~r_button_debounced_d)) begin
                        r_button_first <= r_button_debounced & ~r_button_debounced_d;
                        r_button_chord_cnt <= 0;
                        if (r_button_debounced == 2'b11) begin
                            r_button_event <= 2'b11;
                            r_button_state <= BUTTON_WAIT_RELEASE;
                        end else begin
                            r_button_state <= BUTTON_COLLECT;
                        end
                    end
                end
                BUTTON_COLLECT: begin
                    if (r_button_debounced == 2'b11) begin
                        r_button_event <= 2'b11;
                        r_button_state <= BUTTON_WAIT_RELEASE;
                    end else if (r_button_chord_cnt == BUTTON_CHORD_CYCLES-1) begin
                        // Remember a short first press even if it was released.
                        r_button_event <= r_button_first;
                        r_button_state <= BUTTON_WAIT_RELEASE;
                    end else begin
                        r_button_chord_cnt <= r_button_chord_cnt + 1'b1;
                    end
                end
                BUTTON_WAIT_RELEASE: begin
                    // An ACK alone must not rearm a held button or chord.
                    if (r_button_event == 2'b00 && r_button_debounced == 2'b00)
                        r_button_state <= BUTTON_IDLE;
                end
                default: r_button_state <= BUTTON_WAIT_RELEASE;
            endcase

            if (r_button_sync[0] == r_button_debounced[0]) begin
                r_button_cnt0 <= 0;
            end else if (r_button_cnt0 == BUTTON_DEBOUNCE_CYCLES-1) begin
                r_button_debounced[0] <= r_button_sync[0];
                r_button_cnt0 <= 0;
            end else begin
                r_button_cnt0 <= r_button_cnt0 + 1;
            end

            if (r_button_sync[1] == r_button_debounced[1]) begin
                r_button_cnt1 <= 0;
            end else if (r_button_cnt1 == BUTTON_DEBOUNCE_CYCLES-1) begin
                r_button_debounced[1] <= r_button_sync[1];
                r_button_cnt1 <= 0;
            end else begin
                r_button_cnt1 <= r_button_cnt1 + 1;
            end
        end
    end

    assign w_mmio_data_o =    (r_dmem_addr_i[7:0]==8'h00) ? r_MPU_ayax :
                              (r_dmem_addr_i[7:0]==8'h04) ? r_MPU_gxaz :
                              (r_dmem_addr_i[7:0]==8'h08) ? r_MPU_gzgy :
                              (r_dmem_addr_i[7:0]==8'h10) ? r_timer    :
                              (r_dmem_addr_i[7:0]==8'h44) ? {30'd0, r_button_event} : 0;

endmodule

/******************************************************************************************/
// (0,0) stop, (0,1) normal rotation, (1,0) reverse rotation, (1,1) brake
/******************************************************************************************/
module tb6612fng (
    input  wire         clk_i,    //input clock in config.vh
    input  wire         we_i,     //dbus_addr==32'h3000_0040 & dbus_we
    input  wire [31:0]  ctrl_i,   //in1, in2, duty[7:0]
    output wire         stby_o,   //after cnt == 0x0100_0000 , high
    output wire         in1_o,    //control motor rotation
    output wire         in2_o,    //control motor rotation
    output wire         pwm_o     //pwm control signal  
);

    reg [31:0] r_motor_ctrl = 0;
    always@(posedge clk_i) begin
        if (we_i) r_motor_ctrl <= ctrl_i;
    end
    assign in1_o  = r_motor_ctrl[17];
    assign in2_o  = r_motor_ctrl[16];

    reg [31:0] r_cnt = 0;
    always@(posedge clk_i) r_cnt <= r_cnt + 1;

    reg r_motor_stby = 0;
    always@(posedge clk_i) if(r_cnt[27]) r_motor_stby <= 1;
    assign stby_o = r_motor_stby;

    // clk_i mhz / 2048 cycle < 100khz 
    wire [10:0] dutyx8 = {r_motor_ctrl[7:0], 3'b111};
    assign pwm_o  = (r_cnt[10:0] <= dutyx8);
    
endmodule

`resetall
