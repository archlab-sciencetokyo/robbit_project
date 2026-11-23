// Tang Nano 20K board wrapper for robbit-tang main.v.
// build.tcl generates the 27 -> 72 -> 80 MHz PLL cascade.
// Set this module, not "main", as the top module.
module tangnano20k_top (
    input  wire       clk_i,
    inout  wire       i2c_scl,
    inout  wire       i2c_sda,
    output wire       motor_stby,
    output wire       motor_ain1,
    output wire       motor_ain2,
    output wire       motor_pwma,
    input  wire [1:0] button,
    output wire       led_o,
    output wire       st7789_SDA,
    output wire       st7789_SCL,
    output wire       st7789_DC,
    output wire       st7789_RES
);
    wire clk_ref;
    wire clk_sys;
    wire pll_ref_lock;
    wire pll_sys_lock;
    wire pll_lock = pll_ref_lock && pll_sys_lock;
    Gowin_rPLL_ref u_rpll_ref (
        .clkin  (clk_i),
        .clkout (clk_ref),
        .lock   (pll_ref_lock)
    );
    Gowin_rPLL u_rpll (
        .clkin  (clk_ref),
        .clkout (clk_sys),
        .lock   (pll_sys_lock)
    );

    main u_main (
        .clk_i      (clk_sys),
        .locked_i   (pll_lock),
        .scl        (i2c_scl),
        .sda        (i2c_sda),
        .motor_stby (motor_stby),
        .motor_ain1 (motor_ain1),
        .motor_ain2 (motor_ain2),
        .motor_pwma (motor_pwma),
        .button     (button),
        .led_o      (led_o),
        .st7789_SDA (st7789_SDA),
        .st7789_SCL (st7789_SCL),
        .st7789_DC  (st7789_DC),
        .st7789_RES (st7789_RES)
    );
endmodule
