library ieee;
use ieee.std_logic_1164.all;

entity sys_bus is
  port (
    clk      : in std_logic;
    addr     : in std_logic_vector(15 downto 0);
    rw_n     : in std_logic;
    data_in  : in std_logic_vector(7 downto 0);
    data_out : out std_logic_vector(7 downto 0)
  );
end sys_bus;

architecture rtl of sys_bus is
  -- Memory map
  -- 0x0000 - 0x07FF : 2KB RAM
  -- 0x8000 - 0xFFFF : ROM (BIOS, COE-initialized)
  --
  -- NOTE: Create these blocks using Xilinx ISE "Block Memory Generator" IP.
  -- - RAM: 2KB (11-bit address), 8-bit data, single-port, read/write.
  -- - ROM: 32KB (15-bit address), 8-bit data, single-port, read-only,
  --        initialized from a .coe file.
  component ram_2k
    port (
      clka  : in std_logic;
      wea   : in std_logic_vector(0 downto 0);
      addra : in std_logic_vector(10 downto 0);
      dina  : in std_logic_vector(7 downto 0);
      douta : out std_logic_vector(7 downto 0)
    );
  end component;

  component rom_bios
    port (
      clka  : in std_logic;
      addra : in std_logic_vector(14 downto 0);
      douta : out std_logic_vector(7 downto 0)
    );
  end component;

  signal ram_sel  : std_logic;
  signal rom_sel  : std_logic;
  signal ram_we   : std_logic_vector(0 downto 0);
  signal ram_data : std_logic_vector(7 downto 0);
  signal rom_data : std_logic_vector(7 downto 0);
begin
  ram_sel <= '1' when addr(15 downto 11) = "00000" else '0'; -- 0x0000-0x07FF
  rom_sel <= '1' when addr(15) = '1' else '0';               -- 0x8000-0xFFFF

  ram_we(0) <= '1' when (ram_sel = '1' and rw_n = '0') else '0';

  u_ram : ram_2k
    port map(
      clka  => clk,
      wea   => ram_we,
      addra => addr(10 downto 0),
      dina  => data_in,
      douta => ram_data
    );

  u_rom : rom_bios
    port map(
      clka  => clk,
      addra => addr(14 downto 0),
      douta => rom_data
    );

  data_out <= rom_data when rom_sel = '1' else
              ram_data when ram_sel = '1' else
              (others => '0');
end rtl;
