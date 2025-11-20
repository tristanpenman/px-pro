library ieee;
use ieee.std_logic_1164.all;

entity cpu_core is
  port (
    clk : in std_logic
  );
end cpu_core;

architecture rtl of cpu_core is
  signal mode_s : std_logic_vector(1 downto 0) := "00"; -- plain 6502
begin
--  u_t65: entity work.T65
--    port map(
--      Mode => mode_s
--    );
end rtl;
