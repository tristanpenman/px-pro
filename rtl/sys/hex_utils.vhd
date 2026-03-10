library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

package hex_utils is
  subtype byte_t   is std_logic_vector(7 downto 0);
  subtype nibble_t is std_logic_vector(3 downto 0);

  function is_hex_char(c : std_logic_vector(7 downto 0)) return boolean;
  function hex_nibble(c : std_logic_vector(7 downto 0)) return nibble_t;
  function nibble_hex(n : std_logic_vector(3 downto 0)) return byte_t;
end package;

package body hex_utils is
  function is_hex_char(c : std_logic_vector(7 downto 0)) return boolean is
  begin
    return (c >= x"30" and c <= x"39") or
           (c >= x"41" and c <= x"46") or
           (c >= x"61" and c <= x"66");
  end function;

  function hex_nibble(c : std_logic_vector(7 downto 0)) return nibble_t is
    variable n : unsigned(3 downto 0);
  begin
    if c >= x"30" and c <= x"39" then
      n := unsigned(c(3 downto 0));
    else
      -- Works for both upper/lower case: 'A'/'a' -> 10 .. 'F'/'f' -> 15
      n := unsigned(c(3 downto 0)) + 9;
    end if;
    return std_logic_vector(n);
  end function;

  function nibble_hex(n : std_logic_vector(3 downto 0)) return byte_t is
    variable c   : std_logic_vector(7 downto 0);
    variable n_u : unsigned(3 downto 0);
  begin
    n_u := unsigned(n);
    if n_u < 10 then
      c := std_logic_vector(to_unsigned(48 + to_integer(n_u), 8));
    else
      c := std_logic_vector(to_unsigned(65 + to_integer(n_u) - 10, 8));
    end if;
    return c;
  end function;
end package body;
