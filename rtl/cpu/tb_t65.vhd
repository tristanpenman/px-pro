library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_t65 is
end entity tb_t65;

architecture sim of tb_t65 is
  constant clk_period : time := 20 ns;

  signal clk        : std_logic := '0';
  signal reset_n    : std_logic := '0';
  signal enable     : std_logic := '0';
  signal run        : std_logic := '0';
  signal step_pulse : std_logic := '0';

  signal mode    : std_logic_vector(1 downto 0) := "00"; -- 6502
  signal rdy     : std_logic := '1';
  signal abort_n : std_logic := '1';
  signal irq_n   : std_logic := '1';
  signal nmi_n   : std_logic := '1';
  signal so_n    : std_logic := '1';

  signal r_w_n : std_logic;
  signal sync  : std_logic;
  signal ef    : std_logic;
  signal mf    : std_logic;
  signal xf    : std_logic;
  signal ml_n  : std_logic;
  signal vp_n  : std_logic;
  signal vda   : std_logic;
  signal vpa   : std_logic;

  signal addr : std_logic_vector(23 downto 0);
  signal di   : std_logic_vector(7 downto 0);
  signal do   : std_logic_vector(7 downto 0);

  signal pc_mon : std_logic_vector(15 downto 0) := (others => '0');
  signal a_mon  : std_logic_vector(7 downto 0) := (others => '0');
  signal x_mon  : std_logic_vector(7 downto 0) := (others => '0');
  signal y_mon  : std_logic_vector(7 downto 0) := (others => '0');
  signal p_mon  : std_logic_vector(7 downto 0) := (others => '0');
  signal sp_mon : std_logic_vector(7 downto 0) := (others => '0');

  type ram_t is array (0 to 2047) of std_logic_vector(7 downto 0);
  signal ram : ram_t := (others => (others => '0'));

  type rom_t is array (0 to 65535) of std_logic_vector(7 downto 0);
  constant rom : rom_t := (
    16#8000# => x"A9", -- LDA #$42
    16#8001# => x"42",
    16#8002# => x"AA", -- TAX
    16#8003# => x"A8", -- TAY
    16#8004# => x"8D", -- STA $0200
    16#8005# => x"00",
    16#8006# => x"02",
    16#8007# => x"8E", -- STX $0201
    16#8008# => x"01",
    16#8009# => x"02",
    16#800A# => x"8C", -- STY $0202
    16#800B# => x"02",
    16#800C# => x"02",
    16#800D# => x"08", -- PHP
    16#800E# => x"68", -- PLA
    16#800F# => x"8D", -- STA $0203 (P)
    16#8010# => x"03",
    16#8011# => x"02",
    16#8012# => x"BA", -- TSX
    16#8013# => x"8E", -- STX $0204 (SP)
    16#8014# => x"04",
    16#8015# => x"02",
    16#8016# => x"4C", -- JMP $8000
    16#8017# => x"00",
    16#8018# => x"80",
    16#FFFC# => x"00", -- reset vector low
    16#FFFD# => x"80", -- reset vector high
    others   => x"EA"  -- NOP
  );
begin
  enable <= run or step_pulse;

  clk_gen : process
  begin
    clk <= '0';
    wait for clk_period / 2;
    clk <= '1';
    wait for clk_period / 2;
  end process;

  stim : process
  begin
    reset_n <= '0';
    run <= '0';
    wait for 5 * clk_period;
    reset_n <= '1';

    -- single-step a handful of cycles
    for i in 0 to 15 loop
      wait until rising_edge(clk);
      step_pulse <= '1';
      wait until rising_edge(clk);
      step_pulse <= '0';
    end loop;

    -- then run continuously
    run <= '1';
    wait for 20 * clk_period;
    run <= '0';

    wait;
  end process;

  di_mux : process(addr, ram)
    variable addr_u : unsigned(15 downto 0);
  begin
    addr_u := unsigned(addr(15 downto 0));
    if addr_u <= 16#07FF# then
      di <= ram(to_integer(addr_u));
    else
      di <= rom(to_integer(addr_u));
    end if;
  end process;

  mem_write : process(clk)
    variable addr_u : unsigned(15 downto 0);
  begin
    if rising_edge(clk) then
      addr_u := unsigned(addr(15 downto 0));
      if r_w_n = '0' then
        if addr_u <= 16#07FF# then
          ram(to_integer(addr_u)) <= do;
        end if;
        if addr_u = 16#0200# then
          a_mon <= do;
          report "A <= " & integer'image(to_integer(unsigned(do)));
        elsif addr_u = 16#0201# then
          x_mon <= do;
          report "X <= " & integer'image(to_integer(unsigned(do)));
        elsif addr_u = 16#0202# then
          y_mon <= do;
          report "Y <= " & integer'image(to_integer(unsigned(do)));
        elsif addr_u = 16#0203# then
          p_mon <= do;
          report "P <= " & integer'image(to_integer(unsigned(do)));
        elsif addr_u = 16#0204# then
          sp_mon <= do;
          report "SP <= " & integer'image(to_integer(unsigned(do)));
        end if;
      end if;

      if sync = '1' then
        pc_mon <= addr(15 downto 0);
        report "PC <= " & integer'image(to_integer(unsigned(addr(15 downto 0))));
      end if;
    end if;
  end process;

  u_t65 : entity work.T65
    port map(
      Mode    => mode,
      Res_n   => reset_n,
      Enable  => enable,
      Clk     => clk,
      Rdy     => rdy,
      Abort_n => abort_n,
      IRQ_n   => irq_n,
      NMI_n   => nmi_n,
      SO_n    => so_n,
      R_W_n   => r_w_n,
      Sync    => sync,
      EF      => ef,
      MF      => mf,
      XF      => xf,
      ML_n    => ml_n,
      VP_n    => vp_n,
      VDA     => vda,
      VPA     => vpa,
      A       => addr,
      DI      => di,
      DO      => do
    );
end architecture sim;
