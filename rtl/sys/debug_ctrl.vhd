library ieee;
use ieee.std_logic_1164.all;

entity debug_ctrl is
  port (
    clk            : in  std_logic;
    rx_data        : in  std_logic_vector(7 downto 0);
    rx_data_strobe : in  std_logic;
    tx_data        : out std_logic_vector(7 downto 0);
    tx_set         : out std_logic;
    dbg_run        : out std_logic;
    dbg_step       : out std_logic
  );
end debug_ctrl;

architecture rtl of debug_ctrl is
  signal run_s : std_logic := '0'; -- start paused by default
begin
  dbg_run <= run_s;

  process(clk)
  begin
    if rising_edge(clk) then
      tx_set <= '0';
      dbg_step <= '0';

      if rx_data_strobe = '1' then
        case rx_data is
          -- run
          when x"72" | x"52" => -- r / R
            run_s <= '1';
            tx_data <= x"52";   -- 'R'
            tx_set <= '1';

          -- halt
          when x"68" | x"48" => -- h / H
            run_s <= '0';
            tx_data <= x"48";   -- 'H'
            tx_set <= '1';

          -- single step
          when x"73" | x"53" => -- s / S
            run_s <= '0';
            dbg_step <= '1';
            tx_data <= x"53";   -- 'S'
            tx_set <= '1';

          when others =>
            tx_data <= x"3F";   -- '?'
            tx_set <= '1';
        end case;
      end if;
    end if;
  end process;
end rtl;
