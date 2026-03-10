library ieee;
use ieee.std_logic_1164.all;

entity px_pro is
  port (
    clk   : in std_logic;
    HSYNC : out std_logic;
    VSYNC : out std_logic;
    Red   : out std_logic_vector(3 downto 0);
    Green : out std_logic_vector(3 downto 0);
    Blue  : out std_logic_vector(3 downto 0);
    RX    : in  std_logic;
    TX    : out std_logic
  );
end px_pro;

architecture rtl of px_pro is
  component clock_divider
    port (
      CLK_IN1  : in std_logic;
      CLK_OUT1 : out std_logic
    );
  end component;

  -- constants
  constant RESET  : std_logic := '1';

  -- system signals
  signal clk_out1 : std_logic;
  
  -- cpu signals
  signal cpu_addr       : std_logic_vector(15 downto 0);
  signal cpu_di         : std_logic_vector(7 downto 0);
  signal cpu_do         : std_logic_vector(7 downto 0);
  signal cpu_rw_n       : std_logic;
  signal cpu_dbg_run    : std_logic;
  signal cpu_dbg_step   : std_logic;
  signal cpu_dbg_halted : std_logic;
  
  -- rs232/debug
  signal rx_data   : std_logic_vector(7 downto 0);
  signal rx_strobe : std_logic;
  signal tx_data   : std_logic_vector(7 downto 0);
  signal tx_set    : std_logic;
  signal tx_ready  : std_logic;
  signal dbg_mem_addr  : std_logic_vector(15 downto 0);
  signal dbg_mem_rd    : std_logic;
  signal dbg_mem_rdata : std_logic_vector(7 downto 0);
  signal dbg_mem_ready : std_logic;
  
  -- temp (keep CPU and bus wired up)
  attribute KEEP : string;
  attribute KEEP of cpu_do : signal is "TRUE";
begin
  u_clock : clock_divider
    port map (
      CLK_IN1  => clk,
      CLK_OUT1 => clk_out1
    );

  u_bus: entity work.sys_bus
    port map(
      clk        => clk_out1,
      addr       => cpu_addr,
      rw_n       => cpu_rw_n,
      data_in    => cpu_do,
      data_out   => cpu_di,
      dbg_halted => cpu_dbg_halted,
      dbg_addr   => dbg_mem_addr,
      dbg_rd     => dbg_mem_rd,
      dbg_rdata  => dbg_mem_rdata,
      dbg_ready  => dbg_mem_ready
    );

  u_cpu: entity work.cpu_core
    port map(
      clk      => clk_out1,
      reset    => reset,
      addr     => cpu_addr,
      data_in  => cpu_di,
      data_out => cpu_do,
      rw_n     => cpu_rw_n
    );

  u_ppu: entity work.ppu_core
    port map(
      clk   => clk_out1,
      Red   => red,
      Green => green,
      Blue  => blue,
      HSYNC => hsync,
      VSYNC => vsync
    );
    
  u_rs232_rx: entity work.rs232_rx
    generic map (
      frequency => 25143000, -- rate from clock divider
      baud => 9600           -- desired baud rate
    )
    port map (
      clk => clk_out1,
      rx => RX,
      data => rx_data,
      data_strobe => rx_strobe
    );
    
  u_rs232_tx: entity work.rs232_tx
    generic map (
      frequency => 25143000, -- rate from clock divider
      baud => 9600           -- desired baud rate
    )
    port map (
      clk => clk_out1,
      data => tx_data,
      ready => tx_ready,
      set => tx_set,
      tx => TX
    );
    
  u_debug_ctrl: entity work.debug_ctrl
    port map (
      clk => clk_out1,
      rx_data => rx_data,
      rx_data_strobe => rx_strobe,
      tx_data => tx_data,
      tx_set => tx_set,
      tx_ready => tx_ready,
      dbg_run => cpu_dbg_run,
      dbg_step => cpu_dbg_step,
      dbg_halted => cpu_dbg_halted,
      mem_addr => dbg_mem_addr,
      mem_rd => dbg_mem_rd,
      mem_rdata => dbg_mem_rdata,
      mem_ready => dbg_mem_ready
    );
end rtl;
