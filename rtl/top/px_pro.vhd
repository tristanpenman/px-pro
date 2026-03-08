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
    RX    : in  STD_LOGIC;
    TX    : out STD_LOGIC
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
  signal cpu_addr : std_logic_vector(15 downto 0);
  signal cpu_di   : std_logic_vector(7 downto 0);
  signal cpu_do   : std_logic_vector(7 downto 0);
  signal cpu_rw_n : std_logic;
  
  -- rs232
  signal echo : STD_LOGIC_VECTOR(7 downto 0);
  signal set  : STD_LOGIC;
  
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
      clk      => clk_out1,
      addr     => cpu_addr,
      rw_n     => cpu_rw_n,
      data_in  => cpu_do,
      data_out => cpu_di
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
      data => echo,
      data_strobe => set
    );
    
  u_rs232_tx: entity work.rs232_tx
    generic map (
      frequency => 25143000, -- rate from clock divider
      baud => 9600           -- desired baud rate
    )
    port map (
      clk => clk_out1,
      data => echo,
      set => set,
      tx => TX
    );
end rtl;
