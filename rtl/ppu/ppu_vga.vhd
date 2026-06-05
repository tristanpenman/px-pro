library ieee;
use ieee.std_logic_1164.all;
use ieee.std_logic_unsigned.all;
use ieee.numeric_std.all;

entity ppu_vga is
  port (
    clk          : in  std_logic;
    bus_addr     : in std_logic_vector(15 downto 0);
    bus_data_in  : in std_logic_vector(7 downto 0);
    bus_data_out : out std_logic_vector(7 downto 0);
    bus_rw_n     : in std_logic;
    bus_sel      : in std_logic;
    ppu_mem_addr : out std_logic_vector(15 downto 0);
    ppu_mem_data : in std_logic_vector(7 downto 0);
    hsync        : out std_logic;
    vsync        : out std_logic;
    red          : out std_logic_vector(3 downto 0);
    green        : out std_logic_vector(3 downto 0);
    blue         : out std_logic_vector(3 downto 0)
  );
end ppu_vga;

architecture rtl of ppu_vga is
  signal hcounter : std_logic_vector(9 downto 0) := (others => '0');
  signal vcounter : std_logic_vector(9 downto 0) := (others => '0');

  constant ht_vis  : integer := 640;
  constant ht_fp   : integer := 16;
  constant ht_sync : integer := 96;
  constant ht_bp   : integer := 48;
  constant ht_total : integer := ht_vis + ht_fp + ht_sync + ht_bp;

  constant vt_vis  : integer := 480;
  constant vt_fp   : integer := 10;
  constant vt_sync : integer := 2;
  constant vt_bp   : integer := 33;
  constant vt_total : integer := vt_vis + vt_fp + vt_sync + vt_bp;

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

  -- choose which buffer to read from, and read every second pixel
  line_buffer_read_index <= hcounter(9 downto 1) when hcounter < ht_vis else (others => '0');

  -- alternate every second line
  line_buffer_display_pixel <= line_buffer_a_pixel when vcounter(1) = '0' else line_buffer_b_pixel;

  -- start writing from left again, once we reach right edge
  line_buffer_reset_write_index <= '1' when hcounter = ht_total - 1 else '0';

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

  do_hcounter: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter = ht_total - 1 then
        hcounter <= (others => '0');
        if vcounter = vt_total - 1 then
          vcounter <= (others => '0');
        else
          vcounter <= vcounter + 1;
        end if;
      else
        hcounter <= hcounter + 1;
      end if;
    end if;
  end process;

  do_rgb: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter < ht_vis and vcounter < vt_vis then
        red <= line_buffer_display_pixel(11 downto 8);
        green <= line_buffer_display_pixel(7 downto 4);
        blue <= line_buffer_display_pixel(3 downto 0);
      else
        red <= (others => '0');
        green <= (others => '0');
        blue <= (others => '0');
      end if;
    end if;
  end process;

  do_hsync: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter > ht_vis - 1 + ht_fp and hcounter < ht_vis + ht_fp + ht_sync then
        hsync <= '1';
      else
        hsync <= '0';
      end if;
    end if;
  end process;

  do_vsync: process(clk)
  begin
    if rising_edge(clk) then
      if vcounter > vt_vis - 1 + vt_fp and vcounter < vt_vis + vt_fp + vt_sync then
        vsync <= '0';
      else
        vsync <= '1';
      end if;
    end if;
  end process;
end rtl;
