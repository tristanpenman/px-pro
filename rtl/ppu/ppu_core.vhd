library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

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
  constant ht_vis   : integer := 640;
  constant ht_total : integer := 800;

  signal hcounter : std_logic_vector(9 downto 0);
  signal vcounter : std_logic_vector(9 downto 0);

  signal ppu_mem_addr : std_logic_vector(15 downto 0);
  signal ppu_mem_data : std_logic_vector(7 downto 0);

  signal line_buffer_read_index : std_logic_vector(8 downto 0);
  signal line_buffer_write_pixel : std_logic_vector(11 downto 0);
  signal line_buffer_a_pixel : std_logic_vector(11 downto 0);
  signal line_buffer_b_pixel : std_logic_vector(11 downto 0);
  signal line_buffer_display_pixel : std_logic_vector(11 downto 0);
  signal line_buffer_a_write_enable : std_logic;
  signal line_buffer_b_write_enable : std_logic;
  signal line_buffer_reset_write_index : std_logic;
begin
  bus_data_out <= (others => '0');
  ppu_mem_data <= (others => '0');

  -- Read every second pixel.
  line_buffer_read_index <= hcounter(9 downto 1)
    when unsigned(hcounter) < to_unsigned(ht_vis, hcounter'length)
    else (others => '0');

  -- Alternate display buffers every second line while the renderer fills the other buffer.
  line_buffer_display_pixel <= line_buffer_a_pixel when vcounter(1) = '0' else line_buffer_b_pixel;

  -- Start writing from left again once the VGA scan reaches the right edge.
  line_buffer_reset_write_index <= '1'
    when unsigned(hcounter) = to_unsigned(ht_total - 1, hcounter'length)
    else '0';

  u_tile_renderer: entity work.ppu_tile_renderer
    port map(
      clk                        => clk,
      hcounter                   => hcounter,
      vcounter                   => vcounter,
      ppu_mem_addr               => ppu_mem_addr,
      ppu_mem_data               => ppu_mem_data,
      line_buffer_write_pixel    => line_buffer_write_pixel,
      line_buffer_a_write_enable => line_buffer_a_write_enable,
      line_buffer_b_write_enable => line_buffer_b_write_enable
    );

  u_line_buffer_a: entity work.ppu_line_buffer
    port map(
      clk               => clk,
      reset_write_index => line_buffer_reset_write_index,
      write_enable      => line_buffer_a_write_enable,
      pixel_in          => line_buffer_write_pixel,
      read_index        => line_buffer_read_index,
      pixel_out         => line_buffer_a_pixel
    );

  u_line_buffer_b: entity work.ppu_line_buffer
    port map(
      clk               => clk,
      reset_write_index => line_buffer_reset_write_index,
      write_enable      => line_buffer_b_write_enable,
      pixel_in          => line_buffer_write_pixel,
      read_index        => line_buffer_read_index,
      pixel_out         => line_buffer_b_pixel
    );

  u_ppu_vga: entity work.ppu_vga
    port map(
      clk      => clk,
      pixel_in => line_buffer_display_pixel,
      hcounter => hcounter,
      vcounter => vcounter,
      red      => red,
      green    => green,
      blue     => blue,
      hsync    => hsync,
      vsync    => vsync
    );
end rtl;
