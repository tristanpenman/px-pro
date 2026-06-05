library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity ppu_line_buffer is
  port (
    clk               : in std_logic;
    reset_write_index : in std_logic;
    write_enable      : in std_logic;
    pixel_in          : in std_logic_vector(11 downto 0);
    read_index        : in std_logic_vector(8 downto 0);
    pixel_out         : out std_logic_vector(11 downto 0)
  );
end ppu_line_buffer;

architecture rtl of ppu_line_buffer is
  type line_buffer_t is array (0 to 319) of std_logic_vector(11 downto 0);
  signal line_buffer : line_buffer_t := (others => (others => '0'));
  signal write_index : integer range 0 to 319 := 0;
begin
  pixel_out <= line_buffer(to_integer(unsigned(read_index)));

  do_write: process(clk)
  begin
    if rising_edge(clk) then
      if reset_write_index = '1' then
        write_index <= 0;
      elsif write_enable = '1' then
        line_buffer(write_index) <= pixel_in;

        if write_index = 319 then
          write_index <= 0;
        else
          write_index <= write_index + 1;
        end if;
      end if;
    end if;
  end process;
end rtl;
