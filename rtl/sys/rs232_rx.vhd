library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity rs232_rx is
  generic (
    frequency   : natural;
    baud        : natural
  );
  port (
    clk         : in  std_logic;
    data        : out std_logic_vector(7 downto 0);
    data_strobe : out std_logic;
    rx          : in  std_logic
  );
end rs232_rx;

architecture rtl of rs232_rx is
  constant clocks_per_sample : natural := frequency / (baud * 4);

  signal oversampled_bits : std_logic_vector(39 downto 0);
  signal baud_x4          : natural range 0 to clocks_per_sample - 1 := 0;
begin
  process(clk)
  begin
    if rising_edge(clk) then
      data_strobe <= '0';

      if baud_x4 = 0 then
        if oversampled_bits(39 downto 37) = "000" then
          data_strobe <= '1';
          data <= oversampled_bits(6)  & oversampled_bits(10)
                & oversampled_bits(14) & oversampled_bits(18)
                & oversampled_bits(22) & oversampled_bits(26)
                & oversampled_bits(30) & oversampled_bits(34);
          oversampled_bits(39 downto 1) <= (others => '1');
          oversampled_bits(0) <= rx;
        else
          oversampled_bits <= oversampled_bits(38 downto 0) & rx;
        end if;
      end if;

      if baud_x4 = clocks_per_sample - 1 then
        baud_x4 <= 0;
      else
        baud_x4 <= baud_x4 + 1;
      end if;
    end if;
  end process;
end rtl;
