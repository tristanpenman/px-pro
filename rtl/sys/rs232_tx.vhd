library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;


entity rs232_tx is
  generic (
    frequency   : natural;
    baud        : natural
  );
  port (
    clk         : in  std_logic;
    tx          : out std_logic;
    ready       : out std_logic;
    set         : in  std_logic;
    data        : in  std_logic_vector(7 downto 0)
  );
end rs232_tx;

architecture rtl of rs232_tx is
  constant clocks_per_bit : natural := frequency / baud;

  signal available : std_logic := '0';
  signal buff      : std_logic_vector(7 downto 0) := (others => '1');
  signal counter   : natural range 0 to clocks_per_bit - 1 := 0;
  signal sent      : unsigned(3 downto 0) := (others => '0');
  signal shiftreg  : std_logic_vector(8 downto 0) := (others => '1');
begin
  tx <= shiftreg(0);
  ready <= '1' when (sent = 15 and available = '0') else '0';

  process(clk)
  begin
    if rising_edge(clk) then
      if set = '1' then
        available <= '1';
        buff <= data;
      end if;

      if counter = clocks_per_bit - 1 then
        counter <= 0;
        if sent = 15 then
          if available = '0' then
            -- keep sending ones to indicate that no input is available
            shiftreg <= (others => '1');
          else
            -- echo the byte back
            shiftreg <= buff & "0";
          end if;
          available <= '0';
          sent <= (others => '0');
        else
          shiftreg <= '1' & shiftreg(8 downto 1);
          sent <= sent + 1;
        end if;
      else
        counter <= counter + 1;
      end if;
    end if;
  end process;
end rtl;
