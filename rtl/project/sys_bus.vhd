library ieee;
use ieee.std_logic_1164.all;

entity sys_bus is
  port (
    clk : in std_logic;
    addr : in std_logic_vector(15 downto 0);
    rw_n : in std_logic;
    data_in : in std_logic_vector(7 downto 0);
    data_out : out std_logic_vector(7 downto 0)
  );
end sys_bus;

architecture rtl of sys_bus is
begin
  data_out <= (others => '0');
end rtl;
