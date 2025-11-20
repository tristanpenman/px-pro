library ieee;
use ieee.std_logic_1164.all;

entity px_pro is
end px_pro;

architecture rtl of px_pro is
begin
  u_cpu: entity work.cpu_core;
  u_ppu: entity work.ppu_core;
end rtl;
