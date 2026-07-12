library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity ppu_tile_renderer is
  port (
    clk                        : in std_logic;
    hcounter                   : in std_logic_vector(9 downto 0);
    vcounter                   : in std_logic_vector(9 downto 0);
    scroll_x                   : in std_logic_vector(7 downto 0);
    scroll_y                   : in std_logic_vector(7 downto 0);
    palette_colour_0           : in std_logic_vector(11 downto 0);
    palette_colour_1           : in std_logic_vector(11 downto 0);
    palette_colour_2           : in std_logic_vector(11 downto 0);
    palette_colour_3           : in std_logic_vector(11 downto 0);
    ppu_mem_addr               : out std_logic_vector(15 downto 0);
    ppu_mem_data               : in std_logic_vector(7 downto 0);
    line_buffer_write_pixel    : out std_logic_vector(11 downto 0);
    line_buffer_a_write_enable : out std_logic;
    line_buffer_b_write_enable : out std_logic
  );
end ppu_tile_renderer;

architecture rtl of ppu_tile_renderer is
  constant ht_vis : integer := 640;
  constant vt_vis : integer := 480;
  constant vt_total : integer := 525;
  constant max_scroll_x : integer := 192;
  constant max_scroll_y : integer := 32;

  function clamp_scroll(
    scroll_value : std_logic_vector(7 downto 0);
    scroll_max : integer
  ) return integer is
    variable scroll_integer : integer;
  begin
    scroll_integer := to_integer(unsigned(scroll_value));

    if scroll_integer > scroll_max then
      return scroll_max;
    end if;

    return scroll_integer;
  end function;

  function line_pixel(
    h_logical : integer;
    v_logical : integer;
    palette_colour_0 : std_logic_vector(11 downto 0);
    palette_colour_1 : std_logic_vector(11 downto 0);
    palette_colour_2 : std_logic_vector(11 downto 0);
    palette_colour_3 : std_logic_vector(11 downto 0)
  ) return std_logic_vector is
    variable tile_x   : integer;
    variable tile_y   : integer;
    variable colour_index : integer;
    variable pixel_12 : std_logic_vector(11 downto 0);
  begin
    if h_logical < 320 and v_logical < 240 then
      tile_x := h_logical / 8;
      tile_y := v_logical / 8;
      colour_index := tile_x mod 4;

      if tile_y mod 2 = 1 then
        colour_index := (colour_index + 2) mod 4;
      end if;

      if colour_index = 0 then
        pixel_12 := palette_colour_0;
      elsif colour_index = 1 then
        pixel_12 := palette_colour_1;
      elsif colour_index = 2 then
        pixel_12 := palette_colour_2;
      else
        pixel_12 := palette_colour_3;
      end if;
    else
      pixel_12 := (others => '0');
    end if;

    return pixel_12;
  end function;
begin
  -- Reserved for the tilemap/tile-data/palette fetch pipeline.
  ppu_mem_addr <= (others => '0');

  do_line_buffer_write: process(
    hcounter,
    vcounter,
    scroll_x,
    scroll_y,
    palette_colour_0,
    palette_colour_1,
    palette_colour_2,
    palette_colour_3,
    ppu_mem_data
  )
    variable h_logical         : integer;
    variable current_v_logical : integer;
    variable target_v_logical : integer;
    variable is_prerender_line : boolean;
  begin
    line_buffer_a_write_enable <= '0';
    line_buffer_b_write_enable <= '0';
    line_buffer_write_pixel <= (others => '0');

    is_prerender_line := unsigned(vcounter) = to_unsigned(vt_total - 1, vcounter'length);

    if unsigned(hcounter) < to_unsigned(ht_vis, hcounter'length) and
       (unsigned(vcounter) < to_unsigned(vt_vis, vcounter'length) or is_prerender_line) then
      if hcounter(0) = '0' then
        h_logical := to_integer(unsigned(hcounter(9 downto 1))) +
                     clamp_scroll(scroll_x, max_scroll_x);

        if is_prerender_line then
          target_v_logical := 0;
        else
          current_v_logical := to_integer(unsigned(vcounter(9 downto 1)));
          target_v_logical := current_v_logical + 1;
        end if;

        target_v_logical := target_v_logical + clamp_scroll(scroll_y, max_scroll_y);
        line_buffer_write_pixel <= line_pixel(
          h_logical,
          target_v_logical,
          palette_colour_0,
          palette_colour_1,
          palette_colour_2,
          palette_colour_3
        );

        if is_prerender_line then
          line_buffer_a_write_enable <= '1';
        elsif vcounter(1) = '0' then
          line_buffer_b_write_enable <= '1';
        else
          line_buffer_a_write_enable <= '1';
        end if;
      end if;
    end if;
  end process;
end rtl;
