library ieee;
use ieee.std_logic_1164.all;

entity ppu_core is
  port (
    clk        : in std_logic;
    bus_addr   : in std_logic_vector(15 downto 0);
    bus_data_in : in std_logic_vector(7 downto 0);
    bus_data_out : out std_logic_vector(7 downto 0);
    bus_rw_n   : in std_logic;
    bus_sel    : in std_logic;
    hsync      : out std_logic;
    vsync      : out std_logic;
    red        : out std_logic_vector(3 downto 0);
    green      : out std_logic_vector(3 downto 0);
    blue       : out std_logic_vector(3 downto 0)
  );
end ppu_core;

architecture rtl of ppu_core is
  signal ppu_mem_addr : std_logic_vector(15 downto 0);
  signal ppu_mem_data : std_logic_vector(7 downto 0);
begin
  ppu_mem_data <= (others => '0');

  u_ppu_vga: entity work.ppu_vga
    port map(
      clk          => clk,
      bus_addr     => bus_addr,
      bus_data_in  => bus_data_in,
      bus_data_out => bus_data_out,
      bus_rw_n     => bus_rw_n,
      bus_sel      => bus_sel,
      ppu_mem_addr => ppu_mem_addr,
      ppu_mem_data => ppu_mem_data,
      red          => red,
      green        => green,
      blue         => blue,
      hsync        => hsync,
      vsync        => vsync
    );
end rtl;
