library ieee;
use ieee.std_logic_1164.all;

entity ppu_core is
  port (
    clk   : in std_logic;
    hsync : out std_logic;
    vsync : out std_logic;
    red   : out std_logic_vector(3 downto 0);
    green : out std_logic_vector(3 downto 0);
    blue  : out std_logic_vector(3 downto 0)
  );
end ppu_core;

architecture rtl of ppu_core is
begin
  u_ppu_vga: entity work.ppu_vga
    port map(
      clk   => clk,
      red   => red,
      green => green,
      blue  => blue,
      hsync => hsync,
      vsync => vsync
    );
end rtl;
