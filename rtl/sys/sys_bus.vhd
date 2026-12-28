library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity sys_bus is
  port (
    addr           : in std_logic_vector(15 downto 0);
    clk            : in std_logic;
    data_in        : in std_logic_vector(7 downto 0);
    data_out       : out std_logic_vector(7 downto 0);
    dbg_cpu_halted : in std_logic;
    dbg_mem_addr   : in std_logic_vector(15 downto 0);
    dbg_mem_rd     : in std_logic;
    dbg_mem_wr     : in std_logic;
    dbg_mem_wdata  : in std_logic_vector(7 downto 0);
    dbg_mem_rdata  : out std_logic_vector(7 downto 0);
    dbg_mem_ready  : out std_logic;
    rw_n           : in std_logic;
    cpu_ready      : out std_logic;
    ppu_addr       : out std_logic_vector(15 downto 0);
    ppu_data_in    : out std_logic_vector(7 downto 0);
    ppu_data_out   : in std_logic_vector(7 downto 0);
    ppu_rw_n       : out std_logic;
    ppu_sel        : out std_logic
  );
end sys_bus;

architecture rtl of sys_bus is
  -- Memory map
  -- 0x0000 - 0x07FF : 2KB RAM
  -- 0x2000 - 0x20FF : PPU registers
  -- 0x4000 - 0x6817 : PPU palette, tilemap and tile data
  -- 0x8000 - 0xFFFF : ROM (BIOS, COE-initialized)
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

  signal ram_sel     : std_logic;
  signal ppu_sel_s   : std_logic;
  signal rom_sel     : std_logic;
  signal ram_we      : std_logic_vector(0 downto 0);
  signal ram_data    : std_logic_vector(7 downto 0);
  signal rom_data    : std_logic_vector(7 downto 0);
  signal mux_addr    : std_logic_vector(15 downto 0);
  signal mux_data_in : std_logic_vector(7 downto 0);
  signal mux_rw_n    : std_logic; -- active low (low = write)
  signal mux_data    : std_logic_vector(7 downto 0);

  -- debug
  signal dbg_req_d      : std_logic := '0';
  signal cpu_read_phase : std_logic := '0';
  signal cpu_ready_s    : std_logic := '0';
begin
  -- CPU owns bus when running. Debug can access memory only when halted.
  mux_addr <= dbg_mem_addr when (dbg_cpu_halted = '1' and (dbg_mem_rd = '1' or dbg_mem_wr = '1')) else addr;
  mux_data_in <= dbg_mem_wdata when (dbg_cpu_halted = '1' and dbg_mem_wr = '1') else data_in;
  mux_rw_n <= '0' when (dbg_cpu_halted = '1' and dbg_mem_wr = '1') else
              '1' when (dbg_cpu_halted = '1') else
              rw_n;

  -- 0x0000 - 0x07FF : 2KB RAM
  ram_sel <= '1' when mux_addr(15 downto 11) = "00000" else '0';

  -- 0x2000 - 0x20FF : PPU registers
  -- 0x4000 - 0x6817 : PPU palette, tilemap and tile data
  ppu_sel_s <= '1' when mux_addr(15 downto 8) = x"20" or
                        (unsigned(mux_addr) >= x"4000" and unsigned(mux_addr) < x"6818")
               else '0';

  -- 0x8000 - 0xFFFF : ROM (BIOS, COE-initialized)
  rom_sel <= '1' when mux_addr(15) = '1' else '0';

  ppu_addr <= mux_addr;
  ppu_data_in <= mux_data_in;
  ppu_rw_n <= mux_rw_n;
  ppu_sel <= ppu_sel_s;

  ram_we(0) <= '1' when (ram_sel = '1' and mux_rw_n = '0') else '0';

  u_ram : ram_2k
    port map(
      clka  => clk,
      wea   => ram_we,
      addra => mux_addr(10 downto 0),
      dina  => mux_data_in,
      douta => ram_data
    );

  u_rom : rom_bios
    port map(
      clka  => clk,
      addra => mux_addr(14 downto 0),
      douta => rom_data
    );

  mux_data <= rom_data when rom_sel = '1' else
              ppu_data_out when ppu_sel_s = '1' else
              ram_data when ram_sel = '1' else
              (others => '0');

  data_out <= mux_data;
  dbg_mem_rdata <= mux_data;
  cpu_ready <= cpu_ready_s;

  process(clk)
  begin
    if rising_edge(clk) then
      dbg_req_d <= (dbg_mem_rd or dbg_mem_wr) and dbg_cpu_halted;
      dbg_mem_ready <= dbg_req_d;

      if dbg_cpu_halted = '1' then
        cpu_ready_s <= '0';
        cpu_read_phase <= '0';
      elsif rw_n = '0' then
        -- T65 ignores rdy during write cycles (really_rdy = Rdy or not WRn_i),
        -- so the write completes in one clock regardless. Prime a wait state so
        -- the read that follows stalls one cycle, giving the synchronous BRAM
        -- time to latch the new address before its data is consumed.
        cpu_ready_s <= '0';
        cpu_read_phase <= '1';
      else
        cpu_ready_s <= cpu_read_phase;
        cpu_read_phase <= not cpu_read_phase;
      end if;
    end if;
  end process;
end rtl;
