library ieee;
use ieee.std_logic_1164.all;

entity px_pro is
  port (
    clk   : in std_logic;
    HSYNC : out std_logic;
    VSYNC : out std_logic;
    Red   : out std_logic_vector(3 downto 0);
    Green : out std_logic_vector(3 downto 0);
    Blue  : out std_logic_vector(3 downto 0);
    RX    : in  std_logic;
    TX    : out std_logic
  );
end px_pro;

architecture rtl of px_pro is
  component clock_divider
    port (
      CLK_IN1  : in std_logic;
      CLK_OUT1 : out std_logic
    );
  end component;

  -- constants
  constant RESET_HOLD_CYCLES : natural := 32;

  -- system signals
  signal clk_main : std_logic;

  -- reset behaviour
  signal reset_n                : std_logic := '0';
  signal reset_count            : natural range 0 to RESET_HOLD_CYCLES := 0;
  signal reset_vector_force_run : std_logic := '0';
  signal reset_vec_fffc_seen    : std_logic := '0';
  signal reset_vec_fffd_seen    : std_logic := '0';

  -- cpu signals
  signal cpu_addr    : std_logic_vector(15 downto 0);
  signal cpu_di      : std_logic_vector(7 downto 0);
  signal cpu_do      : std_logic_vector(7 downto 0);
  signal cpu_rw_n    : std_logic; -- active low (low = write)
  signal cpu_ready_s : std_logic;

  -- ppu bus
  signal ppu_addr     : std_logic_vector(15 downto 0);
  signal ppu_data_in  : std_logic_vector(7 downto 0);
  signal ppu_data_out : std_logic_vector(7 downto 0);
  signal ppu_rw_n     : std_logic;
  signal ppu_sel      : std_logic;

  -- cpu debug
  signal dbg_cpu_run         : std_logic;
  signal dbg_cpu_run_eff     : std_logic;
  signal dbg_cpu_step        : std_logic;
  signal dbg_cpu_step_active : std_logic;
  signal dbg_cpu_halted      : std_logic;
  signal dbg_cpu_halted_eff  : std_logic;
  signal dbg_cpu_pc          : std_logic_vector(15 downto 0);
  signal dbg_cpu_status      : std_logic_vector(7 downto 0);

  -- mem debug
  signal dbg_mem_addr  : std_logic_vector(15 downto 0);
  signal dbg_mem_rd    : std_logic;
  signal dbg_mem_wr    : std_logic;
  signal dbg_mem_wdata : std_logic_vector(7 downto 0);
  signal dbg_mem_rdata : std_logic_vector(7 downto 0);
  signal dbg_mem_ready : std_logic;

  -- rs232
  signal rx_data   : std_logic_vector(7 downto 0);
  signal rx_strobe : std_logic;
  signal tx_data   : std_logic_vector(7 downto 0);
  signal tx_set    : std_logic;
  signal tx_ready  : std_logic;
begin
  -- Hold CPU in reset for a short period at power-up so the core reliably
  -- begins execution from the reset vector when run is enabled via UART.
  process(clk_main)
  begin
    if rising_edge(clk_main) then
      if reset_count = RESET_HOLD_CYCLES then
        reset_n <= '1';
      else
        reset_count <= reset_count + 1;
        reset_n <= '0';
      end if;
    end if;
  end process;

  -- After reset deasserts, force the CPU to run until it has performed both
  -- reset-vector fetch reads ($FFFC then $FFFD). This guarantees the initial
  -- PC is loaded from ROM vectors even when debugger run mode defaults to halt.
  process(clk_main)
  begin
    if rising_edge(clk_main) then
      if reset_n = '0' then
        reset_vector_force_run <= '0';
        reset_vec_fffc_seen <= '0';
        reset_vec_fffd_seen <= '0';
      else
        if reset_vec_fffd_seen = '0' then
          reset_vector_force_run <= '1';
        else
          reset_vector_force_run <= '0';
        end if;

        if cpu_rw_n = '1' and cpu_addr = x"FFFC" then
          reset_vec_fffc_seen <= '1';
        end if;

        if reset_vec_fffc_seen = '1' and cpu_rw_n = '1' and cpu_addr = x"FFFD" then
          reset_vec_fffd_seen <= '1';
        end if;
      end if;
    end if;
  end process;

  dbg_cpu_run_eff <= dbg_cpu_run or reset_vector_force_run;
  -- While a single step is in flight the bus must behave as if the CPU were
  -- running: the ready generator keeps producing wait states and CPU writes
  -- reach memory (sys_bus forces rw_n inactive whenever it sees halted).
  dbg_cpu_halted_eff <= dbg_cpu_halted and not reset_vector_force_run
                        and not dbg_cpu_step_active;

  u_clock : clock_divider
    port map (
      CLK_IN1  => clk,
      CLK_OUT1 => clk_main
    );

  u_bus: entity work.sys_bus
    port map(
      clk            => clk_main,
      addr           => cpu_addr,
      rw_n           => cpu_rw_n,
      data_in        => cpu_do,
      data_out       => cpu_di,
      dbg_cpu_halted => dbg_cpu_halted_eff,
      dbg_mem_addr   => dbg_mem_addr,
      dbg_mem_rd     => dbg_mem_rd,
      dbg_mem_wr     => dbg_mem_wr,
      dbg_mem_wdata  => dbg_mem_wdata,
      dbg_mem_rdata  => dbg_mem_rdata,
      dbg_mem_ready  => dbg_mem_ready,
      cpu_ready      => cpu_ready_s,
      ppu_addr       => ppu_addr,
      ppu_data_in    => ppu_data_in,
      ppu_data_out   => ppu_data_out,
      ppu_rw_n       => ppu_rw_n,
      ppu_sel        => ppu_sel
    );

  u_cpu: entity work.cpu_core
    port map(
      addr            => cpu_addr,
      clk             => clk_main,
      data_in         => cpu_di,
      data_out        => cpu_do,
      dbg_run         => dbg_cpu_run_eff,
      dbg_step        => dbg_cpu_step,
      dbg_step_active => dbg_cpu_step_active,
      rdy             => cpu_ready_s,
      reset_n         => reset_n,
      rw_n            => cpu_rw_n,
      status          => dbg_cpu_status,
      pc              => dbg_cpu_pc
    );

  u_ppu: entity work.ppu_core
    port map(
      clk          => clk_main,
      bus_addr     => ppu_addr,
      bus_data_in  => ppu_data_in,
      bus_data_out => ppu_data_out,
      bus_rw_n     => ppu_rw_n,
      bus_sel      => ppu_sel,
      Red          => red,
      Green        => green,
      Blue         => blue,
      HSYNC        => hsync,
      VSYNC        => vsync
    );

  u_rs232_rx: entity work.rs232_rx
    generic map (
      frequency => 25143000, -- rate from clock divider
      baud      => 9600      -- desired baud rate
    )
    port map (
      clk         => clk_main,
      data        => rx_data,
      data_strobe => rx_strobe,
      rx          => RX
    );

  u_rs232_tx: entity work.rs232_tx
    generic map (
      frequency => 25143000, -- rate from clock divider
      baud      => 9600      -- desired baud rate
    )
    port map (
      clk   => clk_main,
      data  => tx_data,
      ready => tx_ready,
      set   => tx_set,
      tx    => TX
    );

  u_debug_ctrl: entity work.debug_ctrl
    port map (
      clk         => clk_main,
      cpu_reset_n => reset_n,

      -- cpu debug
      dbg_cpu_run    => dbg_cpu_run,
      dbg_cpu_step   => dbg_cpu_step,
      dbg_cpu_halted => dbg_cpu_halted,
      dbg_cpu_status => dbg_cpu_status,
      dbg_cpu_pc     => dbg_cpu_pc,

      -- mem debug
      dbg_mem_addr   => dbg_mem_addr,
      dbg_mem_rd     => dbg_mem_rd,
      dbg_mem_wr     => dbg_mem_wr,
      dbg_mem_wdata  => dbg_mem_wdata,
      dbg_mem_rdata  => dbg_mem_rdata,
      dbg_mem_ready  => dbg_mem_ready,

      -- rs232
      rx_data        => rx_data,
      rx_data_strobe => rx_strobe,
      tx_data        => tx_data,
      tx_set         => tx_set,
      tx_ready       => tx_ready
    );
end rtl;
