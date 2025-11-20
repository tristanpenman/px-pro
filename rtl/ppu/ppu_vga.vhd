library ieee;
use ieee.std_logic_1164.all;
use ieee.std_logic_unsigned.all;

entity ppu_vga is
  port (
    clk   : in  std_logic;
    hsync : out std_logic;
    vsync : out std_logic;
    red   : out std_logic_vector(3 downto 0);
    green : out std_logic_vector(3 downto 0);
    blue  : out std_logic_vector(3 downto 0)
  );
end ppu_vga;

architecture rtl of ppu_vga is
  signal hcounter : std_logic_vector(9 downto 0);
  signal vcounter : std_logic_vector(9 downto 0);

  constant ht_vis  : integer := 640;
  constant ht_fp   : integer := 16;
  constant ht_sync : integer := 96;
  constant ht_bp   : integer := 48;

  constant vt_vis  : integer := 480;
  constant vt_fp   : integer := 10;
  constant vt_sync : integer := 2;
  constant vt_bp   : integer := 33;

begin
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
  begin
    if rising_edge(clk) then
      if hcounter < ht_vis and vcounter < vt_vis then
        if hcounter(3) = '1' then
          red(3 downto 0) <= "1111";
        else
          red(3 downto 0) <= "1100";
        end if;
        if vcounter(3) = '1' then
          green(3 downto 0) <= "1111";
        else
          green(3 downto 0) <= "1000";
        end if;
        blue(3 downto 0) <= "1100";
      else
        red(3 downto 0) <= "0000";
        green(3 downto 0) <= "0000";
        blue(3 downto 0) <= "0000";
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
