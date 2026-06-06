library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity ppu_vga is
  port (
    clk       : in  std_logic;
    pixel_in  : in  std_logic_vector(11 downto 0);
    hcounter  : out std_logic_vector(9 downto 0);
    vcounter  : out std_logic_vector(9 downto 0);
    hsync     : out std_logic;
    vsync     : out std_logic;
    red       : out std_logic_vector(3 downto 0);
    green     : out std_logic_vector(3 downto 0);
    blue      : out std_logic_vector(3 downto 0)
  );
end ppu_vga;

architecture rtl of ppu_vga is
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

  signal hcounter_s : unsigned(9 downto 0) := (others => '0');
  signal vcounter_s : unsigned(9 downto 0) := to_unsigned(vt_total - 1, 10);
begin
  hcounter <= std_logic_vector(hcounter_s);
  vcounter <= std_logic_vector(vcounter_s);

  do_hcounter: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter_s = to_unsigned(ht_total - 1, hcounter_s'length) then
        hcounter_s <= (others => '0');
        if vcounter_s = to_unsigned(vt_total - 1, vcounter_s'length) then
          vcounter_s <= (others => '0');
        else
          vcounter_s <= vcounter_s + 1;
        end if;
      else
        hcounter_s <= hcounter_s + 1;
      end if;
    end if;
  end process;

  do_rgb: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter_s < to_unsigned(ht_vis, hcounter_s'length) and
         vcounter_s < to_unsigned(vt_vis, vcounter_s'length) then
        red <= pixel_in(11 downto 8);
        green <= pixel_in(7 downto 4);
        blue <= pixel_in(3 downto 0);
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
      if hcounter_s > to_unsigned(ht_vis - 1 + ht_fp, hcounter_s'length) and
         hcounter_s < to_unsigned(ht_vis + ht_fp + ht_sync, hcounter_s'length) then
        hsync <= '1';
      else
        hsync <= '0';
      end if;
    end if;
  end process;

  do_vsync: process(clk)
  begin
    if rising_edge(clk) then
      if vcounter_s > to_unsigned(vt_vis - 1 + vt_fp, vcounter_s'length) and
         vcounter_s < to_unsigned(vt_vis + vt_fp + vt_sync, vcounter_s'length) then
        vsync <= '0';
      else
        vsync <= '1';
      end if;
    end if;
  end process;
end rtl;
