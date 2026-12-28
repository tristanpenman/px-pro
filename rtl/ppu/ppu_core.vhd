library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity ppu_core is
  port (
    clk          : in std_logic;
    bus_addr     : in std_logic_vector(15 downto 0);
    bus_data_in  : in std_logic_vector(7 downto 0);
    bus_data_out : out std_logic_vector(7 downto 0);
    bus_rw_n     : in std_logic;
    bus_sel      : in std_logic;
    hsync        : out std_logic;
    vsync        : out std_logic;
    red          : out std_logic_vector(3 downto 0);
    green        : out std_logic_vector(3 downto 0);
    blue         : out std_logic_vector(3 downto 0)
  );
end ppu_core;

architecture rtl of ppu_core is
  component tilemap
    port (
      clka  : in std_logic;
      wea   : in std_logic_vector(0 downto 0);
      addra : in std_logic_vector(10 downto 0);
      dina  : in std_logic_vector(7 downto 0);
      douta : out std_logic_vector(7 downto 0)
    );
  end component;

  component tiledata
    port (
      clka  : in std_logic;
      wea   : in std_logic_vector(0 downto 0);
      addra : in std_logic_vector(12 downto 0);
      dina  : in std_logic_vector(7 downto 0);
      douta : out std_logic_vector(7 downto 0)
    );
  end component;

  constant ht_vis   : integer := 640;
  constant ht_total : integer := 800;

  constant palette_base : integer := 16#4000#;
  constant palette_len  : integer := 24;
  constant tilemap_base : integer := palette_base + palette_len;
  constant tilemap_len  : integer := 64 * 32;
  constant tiledata_base : integer := tilemap_base + tilemap_len;
  constant tiledata_len  : integer := 128 * 8 * 8;

  signal hcounter : std_logic_vector(9 downto 0);
  signal vcounter : std_logic_vector(9 downto 0);

  signal ppu_mem_addr : std_logic_vector(15 downto 0);
  signal ppu_mem_data : std_logic_vector(7 downto 0);

  signal tilemap_sel     : std_logic;
  signal tilemap_we      : std_logic_vector(0 downto 0);
  signal tilemap_addr    : std_logic_vector(10 downto 0);
  signal tilemap_data_in : std_logic_vector(7 downto 0);
  signal tilemap_data    : std_logic_vector(7 downto 0);

  signal tiledata_sel     : std_logic;
  signal tiledata_we      : std_logic_vector(0 downto 0);
  signal tiledata_addr    : std_logic_vector(12 downto 0);
  signal tiledata_data_in : std_logic_vector(7 downto 0);
  signal tiledata_data    : std_logic_vector(7 downto 0);

  type palette_ram_t is array (0 to palette_len - 1) of std_logic_vector(7 downto 0);

  signal palette_ram : palette_ram_t := (others => (others => '0'));
  signal palette_colour_0 : std_logic_vector(11 downto 0);
  signal palette_colour_1 : std_logic_vector(11 downto 0);
  signal palette_colour_2 : std_logic_vector(11 downto 0);
  signal palette_colour_3 : std_logic_vector(11 downto 0);

  signal line_buffer_read_index        : std_logic_vector(8 downto 0);
  signal line_buffer_write_pixel       : std_logic_vector(11 downto 0);
  signal line_buffer_a_pixel           : std_logic_vector(11 downto 0);
  signal line_buffer_b_pixel           : std_logic_vector(11 downto 0);
  signal line_buffer_display_pixel     : std_logic_vector(11 downto 0);
  signal line_buffer_a_write_enable    : std_logic;
  signal line_buffer_b_write_enable    : std_logic;
  signal line_buffer_reset_write_index : std_logic;

  signal scroll_x : std_logic_vector(7 downto 0) := (others => '0');
  signal scroll_y : std_logic_vector(7 downto 0) := (others => '0');
begin
  ppu_mem_data <= (others => '0');

  -- Tile-map addressing
  tilemap_sel <= '1' when unsigned(bus_addr) >= to_unsigned(tilemap_base, bus_addr'length) and
                          unsigned(bus_addr) < to_unsigned(tilemap_base + tilemap_len, bus_addr'length)
                 else '0';
  tilemap_we(0) <= bus_sel and tilemap_sel and not bus_rw_n;
  tilemap_addr <= std_logic_vector(resize(unsigned(bus_addr) - tilemap_base, tilemap_addr'length));
  tilemap_data_in <= bus_data_in;

  -- Tile-data addressing
  tiledata_sel <= '1' when unsigned(bus_addr) >= to_unsigned(tiledata_base, bus_addr'length) and
                           unsigned(bus_addr) < to_unsigned(tiledata_base + tiledata_len, bus_addr'length)
                  else '0';
  tiledata_we(0) <= bus_sel and tiledata_sel and not bus_rw_n;
  tiledata_addr <= std_logic_vector(resize(unsigned(bus_addr) - tiledata_base, tiledata_addr'length));
  tiledata_data_in <= bus_data_in;

  -- Palette extraction.
  palette_colour_0 <= palette_ram(1)(3 downto 0) & palette_ram(0);
  palette_colour_1 <= palette_ram(2) & palette_ram(1)(7 downto 4);
  palette_colour_2 <= palette_ram(4)(3 downto 0) & palette_ram(3);
  palette_colour_3 <= palette_ram(5) & palette_ram(4)(7 downto 4);

  do_bus_read: process(bus_addr, scroll_x, scroll_y, palette_ram,
                       tilemap_sel, tilemap_data, tiledata_sel, tiledata_data)
    variable palette_offset : integer;
  begin
    bus_data_out <= (others => '0');
    palette_offset := to_integer(unsigned(bus_addr)) - palette_base;

    if palette_offset >= 0 and palette_offset < palette_len then
      bus_data_out <= palette_ram(palette_offset);
    elsif tilemap_sel = '1' then
      bus_data_out <= tilemap_data;
    elsif tiledata_sel = '1' then
      bus_data_out <= tiledata_data;
    else
      case bus_addr is
        when x"2000" =>
          bus_data_out <= scroll_x;
        when x"2001" =>
          bus_data_out <= scroll_y;
        when others =>
          null;
      end case;
    end if;
  end process;

  do_bus_write: process(clk)
  begin
    if rising_edge(clk) then
      if bus_sel = '1' and bus_rw_n = '0' then
        if unsigned(bus_addr) >= to_unsigned(palette_base, bus_addr'length) and
           unsigned(bus_addr) < to_unsigned(palette_base + palette_len, bus_addr'length) then
          palette_ram(to_integer(unsigned(bus_addr)) - palette_base) <= bus_data_in;
        else
          case bus_addr is
            when x"2000" =>
              scroll_x <= bus_data_in;
            when x"2001" =>
              scroll_y <= bus_data_in;
            when others =>
              null;
          end case;
        end if;
      end if;
    end if;
  end process;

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
      scroll_x                   => scroll_x,
      scroll_y                   => scroll_y,
      palette_colour_0           => palette_colour_0,
      palette_colour_1           => palette_colour_1,
      palette_colour_2           => palette_colour_2,
      palette_colour_3           => palette_colour_3,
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

  u_tilemap : tilemap
    port map(
      clka  => clk,
      wea   => tilemap_we,
      addra => tilemap_addr(10 downto 0),
      dina  => tilemap_data_in,
      douta => tilemap_data
    );

  u_tiledata : tiledata
    port map(
      clka  => clk,
      wea   => tiledata_we,
      addra => tiledata_addr(12 downto 0),
      dina  => tiledata_data_in,
      douta => tiledata_data
    );
end rtl;
