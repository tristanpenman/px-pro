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

  constant vt_vis  : integer := 480;
  constant vt_fp   : integer := 10;
  constant vt_sync : integer := 2;
  constant vt_bp   : integer := 33;

  constant fb_size : integer := 8192;

  type framebuffer_t is array (0 to fb_size - 1) of std_logic_vector(7 downto 0);
  signal framebuffer : framebuffer_t := (others => (others => '0'));

  signal framebuffer_read_data : std_logic_vector(7 downto 0);
begin
  framebuffer_read_data <= framebuffer(to_integer(unsigned(bus_addr(12 downto 0))));

  bus_data_out <= framebuffer_read_data when bus_sel = '1' else (others => '0');

  do_framebuffer_write: process(clk)
  begin
    if rising_edge(clk) then
      if bus_sel = '1' and bus_rw_n = '0' then
        framebuffer(to_integer(unsigned(bus_addr(12 downto 0)))) <= bus_data_in;
      end if;
    end if;
  end process;

  do_hcounter: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter = ht_vis + ht_fp + ht_sync + ht_bp - 1 then
        hcounter <= (others => '0');
        if vcounter = vt_vis + vt_fp + vt_sync + vt_bp - 1 then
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
    variable h_logical     : integer;
    variable v_logical     : integer;
    variable pixel_index   : integer;
    variable src_index     : integer;
    variable pixel_12      : std_logic_vector(11 downto 0);
    variable low_byte      : std_logic_vector(7 downto 0);
    variable high_byte     : std_logic_vector(7 downto 0);
  begin
    if rising_edge(clk) then
      if hcounter < ht_vis and vcounter < vt_vis then
        h_logical := to_integer(unsigned(hcounter(9 downto 1)));
        v_logical := to_integer(unsigned(vcounter(9 downto 1)));

        pixel_index := (v_logical * 320) + h_logical;
        src_index := (pixel_index * 3) / 2;

        if src_index + 1 < fb_size then
          low_byte := framebuffer(src_index);
          high_byte := framebuffer(src_index + 1);

          if (pixel_index mod 2) = 0 then
            pixel_12 := (high_byte(3 downto 0) & low_byte);
          else
            pixel_12 := (high_byte & low_byte(7 downto 4));
          end if;

          red <= pixel_12(11 downto 8);
          green <= pixel_12(7 downto 4);
          blue <= pixel_12(3 downto 0);
        else
          red <= (others => '0');
          green <= (others => '0');
          blue <= (others => '0');
        end if;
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
