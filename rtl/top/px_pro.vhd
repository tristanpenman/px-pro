library ieee;
use ieee.std_logic_1164.all;

entity px_pro is
  port (
    clk   : in std_logic;
    HSYNC : out std_logic;
    VSYNC : out std_logic;
    Red   : out std_logic_vector(3 downto 0);
    Green : out std_logic_vector(3 downto 0);
    Blue  : out std_logic_vector(3 downto 0)
  );
end px_pro;

architecture rtl of px_pro is
  component clock_divider
    port (
      CLK_IN1  : in std_logic;
      CLK_OUT1 : out std_logic
    );
  end component;

  signal clk_out1 : std_logic;
  signal reset    : std_logic := '1';
begin
  clock : clock_divider
    port map (
      -- Clock in ports
      CLK_IN1 => clk,
      -- Clock out ports
      CLK_OUT1 => clk_out1
    );

  u_cpu: entity work.cpu_core
    port map(
      clk => clk_out1,
      reset => reset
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
end rtl;
