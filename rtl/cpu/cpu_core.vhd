library ieee;
use ieee.std_logic_1164.all;

entity cpu_core is
  port (
    clk : in std_logic;
    reset : in std_logic
  );
end cpu_core;

architecture rtl of cpu_core is
  signal data_s   : std_logic_vector(7 downto 0) := "00000000";
  signal enable_s : std_logic := '1';
  signal mode_s   : std_logic_vector(1 downto 0) := "00"; -- plain 6502
begin
  u_t65: entity work.T65
    port map(
      Mode => mode_s,
      res_n => reset,      -- the _n suffix means active low (reset when 0)
      clk => clk,
      enable => enable_s,
      DI => data_s         -- data input / split from bidirectional data bus
    );
end rtl;
