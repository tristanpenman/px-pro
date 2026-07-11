library ieee;
use ieee.std_logic_1164.all;

library work;
use work.T65_Pack.all;

entity cpu_core is
  port (
    addr            : out std_logic_vector(15 downto 0);
    clk             : in std_logic;
    data_in         : in std_logic_vector(7 downto 0);
    data_out        : out std_logic_vector(7 downto 0);
    dbg_run         : in std_logic;
    dbg_step        : in std_logic;
    dbg_step_active : out std_logic;
    rdy             : in std_logic;
    reset_n         : in std_logic; -- active low
    rw_n            : out std_logic; -- active low (low = write)
    status          : out std_logic_vector(7 downto 0);
    pc              : out std_logic_vector(15 downto 0)
  );
end cpu_core;

architecture rtl of cpu_core is
  constant mode_s : std_logic_vector(1 downto 0) := "00"; -- plain 6502

  signal a_t65          : std_logic_vector(23 downto 0);
  signal enable_s       : std_logic;
  signal rw_n_s         : std_logic; -- active low (low = write)
  signal step_pending_s : std_logic := '0';
  signal dbg_t65        : T_t65_dbg;
  signal dbg_regs       : std_logic_vector(63 downto 0);
begin
  -- Execute continuously while running, or for one bus cycle when stepping.
  -- A read cycle needs rdy = '1' to complete (and rdy is a wait-state input,
  -- not free-running while halted), so a single-clock step pulse is latched
  -- into step_pending_s and enable is held until the cycle actually completes:
  -- rdy = '1' for reads, or unconditionally for writes, which T65 cannot
  -- stall (really_rdy = Rdy or not WRn_i).
  enable_s        <= dbg_run or dbg_step or step_pending_s;
  dbg_step_active <= dbg_step or step_pending_s;

  process(clk)
  begin
    if rising_edge(clk) then
      if reset_n = '0' then
        step_pending_s <= '0';
      elsif rdy = '1' or rw_n_s = '0' then
        step_pending_s <= '0';
      elsif dbg_step = '1' then
        step_pending_s <= '1';
      end if;
    end if;
  end process;

  rw_n <= rw_n_s;

  u_t65: entity work.T65
    port map(
      Mode    => mode_s,    -- set the kind of processor we want
      clk     => clk,       -- wire up clock
      enable  => enable_s,  -- enable process
      rdy     => rdy,       -- wait-state control for synchronous memory reads
      res_n   => reset_n,   -- the _n suffix means active low (reset when 0)
      Abort_n => '1',
      IRQ_n   => '1',
      NMI_n   => '1',
      SO_n    => '1',
      A       => a_t65,     -- 24-bit address
      DI      => data_in,   -- data input / split from bidirectional data bus
      DO      => data_out,  -- data output
      R_W_n   => rw_n_s,    -- whether to read or write from the bus
      DEBUG   => dbg_t65,
      REGS    => dbg_regs
    );

  -- only 65C816 uses highest 8 bits, we just want 16 bits
  addr <= a_t65(15 downto 0);

  -- extract status register for debugging
  status <= dbg_t65.P;

  -- extract program counter for debugging
  pc <= dbg_regs(63 downto 48);
end rtl;
