library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use work.ppu_timing.all;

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
  signal hcounter_s : unsigned(9 downto 0) := (others => '0');
  signal vcounter_s : unsigned(9 downto 0) := to_unsigned(v_total - 1, 10);
begin
  hcounter <= std_logic_vector(hcounter_s);
  vcounter <= std_logic_vector(vcounter_s);

  do_hcounter: process(clk)
  begin
    if rising_edge(clk) then
      if hcounter_s = to_unsigned(h_total - 1, hcounter_s'length) then
        hcounter_s <= (others => '0');
        if vcounter_s = to_unsigned(v_total - 1, vcounter_s'length) then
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
      if hcounter_s < to_unsigned(h_visible, hcounter_s'length) and
         vcounter_s < to_unsigned(v_visible, vcounter_s'length) then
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
      if hcounter_s >= to_unsigned(h_visible + h_front_porch, hcounter_s'length) and
         hcounter_s < to_unsigned(h_visible + h_front_porch + h_sync_width, hcounter_s'length) then
        hsync <= '1';
      else
        hsync <= '0';
      end if;
    end if;
  end process;

  do_vsync: process(clk)
  begin
    if rising_edge(clk) then
      if vcounter_s >= to_unsigned(v_visible + v_front_porch, vcounter_s'length) and
         vcounter_s < to_unsigned(v_visible + v_front_porch + v_sync_width, vcounter_s'length) then
        vsync <= '0';
      else
        vsync <= '1';
      end if;
    end if;
  end process;
end rtl;
