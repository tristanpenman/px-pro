library ieee;
use ieee.std_logic_1164.all;

library work;
use work.hex_utils.all;

entity debug_ctrl is
  port (
    clk            : in  std_logic;
    cpu_reset_n    : in  std_logic;
    rx_data        : in  std_logic_vector(7 downto 0);
    rx_data_strobe : in  std_logic;
    tx_data        : out std_logic_vector(7 downto 0);
    tx_ready       : in  std_logic;
    tx_set         : out std_logic;
    dbg_cpu_halted : out std_logic;
    dbg_cpu_run    : out std_logic;
    dbg_cpu_step   : out std_logic;
    dbg_cpu_status : in  std_logic_vector(7 downto 0);
    dbg_cpu_pc     : in  std_logic_vector(15 downto 0);
    dbg_mem_addr   : out std_logic_vector(15 downto 0);
    dbg_mem_rd     : out std_logic;
    dbg_mem_wr     : out std_logic;
    dbg_mem_wdata  : out std_logic_vector(7 downto 0);
    dbg_mem_rdata  : in  std_logic_vector(7 downto 0);
    dbg_mem_ready  : in  std_logic
  );
end debug_ctrl;

architecture rtl of debug_ctrl is
  constant BOOT_GAP_CYCLES : natural := 50000;

  type mem_cmd_state_t is (
    CMD_IDLE,
    CMD_WAIT_SPACE,
    CMD_HEX0,
    CMD_HEX1,
    CMD_HEX2,
    CMD_HEX3,
    CMD_WAIT_DATA,
    CMD_WAIT_BYTE_SPACE,
    CMD_BYTE_HEX0,
    CMD_BYTE_HEX1,
    CMD_WRITE_ASSERT,
    CMD_WRITE_WAIT,
    CMD_TX_ACK,
    CMD_TX_ACK_ACCEPT,
    CMD_TX_HI,
    CMD_TX_HI_ACCEPT,
    CMD_TX_LO,
    CMD_TX_LO_ACCEPT,
    CMD_TX_N3,
    CMD_TX_N3_ACCEPT,
    CMD_TX_N2,
    CMD_TX_N2_ACCEPT,
    CMD_TX_N1,
    CMD_TX_N1_ACCEPT,
    CMD_TX_N0,
    CMD_TX_N0_ACCEPT
  );

  signal run_s                : std_logic := '0'; -- start paused by default
  signal boot_phase           : natural range 0 to 3 := 0;
  signal boot_gap_count       : natural range 0 to BOOT_GAP_CYCLES := 0;
  signal mem_cmd_state        : mem_cmd_state_t := CMD_IDLE;
  signal addr_accum           : std_logic_vector(15 downto 0) := (others => '0');
  signal byte_latched         : std_logic_vector(7 downto 0) := (others => '0');
  signal word_latched         : std_logic_vector(15 downto 0) := (others => '0');
  signal mem_addr_s           : std_logic_vector(15 downto 0) := (others => '0');
  signal mem_wdata_s          : std_logic_vector(7 downto 0) := (others => '0');
  signal mem_write_cmd        : std_logic := '0';
  signal reset_n_d            : std_logic := '0';
  signal reset_notice_pending : std_logic := '0';

begin
  dbg_cpu_run    <= run_s;
  dbg_cpu_halted <= not run_s;
  dbg_mem_addr   <= mem_addr_s;
  dbg_mem_wdata  <= mem_wdata_s;

  process(clk)
  begin
    if rising_edge(clk) then
      tx_set <= '0';
      dbg_cpu_step <= '0';
      dbg_mem_rd <= '0';
      dbg_mem_wr <= '0';

      if cpu_reset_n = '0' and reset_n_d = '1' then
        reset_notice_pending <= '1';
      end if;
      reset_n_d <= cpu_reset_n;

      if boot_phase = 0 then
        if tx_ready = '1' then
          tx_data <= x"50"; -- 'P'
          tx_set <= '1';
          boot_phase <= 1;
        end if;
      elsif boot_phase = 1 then
        if boot_gap_count = BOOT_GAP_CYCLES then
          boot_gap_count <= 0;
          boot_phase <= 2;
        else
          boot_gap_count <= boot_gap_count + 1;
        end if;
      elsif boot_phase = 2 then
        if tx_ready = '1' then
          tx_data <= x"58"; -- 'X'
          tx_set <= '1';
          boot_phase <= 3;
        end if;
      elsif reset_notice_pending = '1' and mem_cmd_state = CMD_IDLE then
        if tx_ready = '1' then
          tx_data <= x"21"; -- '!'
          tx_set <= '1';
          reset_notice_pending <= '0';
        end if;
      elsif mem_cmd_state = CMD_WAIT_DATA then
        dbg_mem_rd <= '1';
        if dbg_mem_ready = '1' then
          byte_latched <= dbg_mem_rdata;
          mem_cmd_state <= CMD_TX_HI;
        end if;
      elsif mem_cmd_state = CMD_WRITE_ASSERT then
        dbg_mem_wr <= '1';
        mem_cmd_state <= CMD_WRITE_WAIT;
      elsif mem_cmd_state = CMD_WRITE_WAIT then
        if dbg_mem_ready = '1' then
          mem_cmd_state <= CMD_TX_ACK;
        end if;
      elsif mem_cmd_state = CMD_TX_ACK then
        if tx_ready = '1' then
          tx_data <= x"57"; -- 'W'
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_ACK_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_ACK_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_IDLE;
        end if;
      elsif mem_cmd_state = CMD_TX_HI then
        if tx_ready = '1' then
          tx_data <= nibble_hex(byte_latched(7 downto 4));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_HI_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_HI_ACCEPT then
        -- `tx_ready` is level-based, so wait until it drops to confirm
        -- the byte has actually been accepted before moving on.
        if tx_ready = '0' then
          mem_cmd_state <= CMD_TX_LO;
        end if;
      elsif mem_cmd_state = CMD_TX_LO then
        if tx_ready = '1' then
          tx_data <= nibble_hex(byte_latched(3 downto 0));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_LO_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_N3 then
        if tx_ready = '1' then
          tx_data <= nibble_hex(word_latched(15 downto 12));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_N3_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_N3_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_TX_N2;
        end if;
      elsif mem_cmd_state = CMD_TX_N2 then
        if tx_ready = '1' then
          tx_data <= nibble_hex(word_latched(11 downto 8));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_N2_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_N2_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_TX_N1;
        end if;
      elsif mem_cmd_state = CMD_TX_N1 then
        if tx_ready = '1' then
          tx_data <= nibble_hex(word_latched(7 downto 4));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_N1_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_N1_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_TX_N0;
        end if;
      elsif mem_cmd_state = CMD_TX_N0 then
        if tx_ready = '1' then
          tx_data <= nibble_hex(word_latched(3 downto 0));
          tx_set <= '1';
          mem_cmd_state <= CMD_TX_N0_ACCEPT;
        end if;
      elsif mem_cmd_state = CMD_TX_N0_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_IDLE;
        end if;
      elsif mem_cmd_state = CMD_TX_LO_ACCEPT then
        if tx_ready = '0' then
          mem_cmd_state <= CMD_IDLE;
        end if;
      elsif rx_data_strobe = '1' then
        case mem_cmd_state is
          when CMD_IDLE =>
            case rx_data is
              -- run
              when x"72" | x"52" => -- r / R
                run_s <= '1';
                tx_data <= x"52";   -- 'R'
                tx_set <= '1';

              -- halt
              when x"68" | x"48" => -- h / H
                run_s <= '0';
                tx_data <= x"48";   -- 'H'
                tx_set <= '1';

              -- single step
              when x"73" | x"53" => -- s / S
                run_s <= '0';
                dbg_cpu_step <= '1';
                tx_data <= x"53";   -- 'S'
                tx_set <= '1';

              -- print status register
              when x"70" | x"50" => -- p / P
                byte_latched <= dbg_cpu_status;
                mem_cmd_state <= CMD_TX_HI;

              -- print program counter register
              when x"63" | x"43" => -- c / C
                word_latched <= dbg_cpu_pc;
                mem_cmd_state <= CMD_TX_N3;

              -- memory read command
              when x"6D" | x"4D" => -- m / M
                if run_s = '0' then
                  addr_accum <= (others => '0');
                  mem_write_cmd <= '0';
                  mem_cmd_state <= CMD_WAIT_SPACE;
                else
                  tx_data <= x"3F";
                  tx_set <= '1';
                end if;

              -- memory write command
              when x"77" | x"57" => -- w / W
                if run_s = '0' then
                  addr_accum <= (others => '0');
                  mem_write_cmd <= '1';
                  mem_cmd_state <= CMD_WAIT_SPACE;
                else
                  tx_data <= x"3F";
                  tx_set <= '1';
                end if;

              -- ignore line terminators commonly sent by serial terminals
              when x"0A" | x"0D" => null;

              when others =>
                tx_data <= x"3F";   -- '?'
                tx_set <= '1';
            end case;

          when CMD_WAIT_SPACE =>
            if rx_data = x"20" then
              mem_cmd_state <= CMD_HEX0;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_HEX0 =>
            if is_hex_char(rx_data) then
              addr_accum(15 downto 12) <= hex_nibble(rx_data);
              mem_cmd_state <= CMD_HEX1;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_HEX1 =>
            if is_hex_char(rx_data) then
              addr_accum(11 downto 8) <= hex_nibble(rx_data);
              mem_cmd_state <= CMD_HEX2;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_HEX2 =>
            if is_hex_char(rx_data) then
              addr_accum(7 downto 4) <= hex_nibble(rx_data);
              mem_cmd_state <= CMD_HEX3;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_HEX3 =>
            if is_hex_char(rx_data) then
              addr_accum(3 downto 0) <= hex_nibble(rx_data);
              mem_addr_s <= addr_accum(15 downto 4) & hex_nibble(rx_data);
              if mem_write_cmd = '1' then
                mem_cmd_state <= CMD_WAIT_BYTE_SPACE;
              else
                mem_cmd_state <= CMD_WAIT_DATA;
              end if;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_WAIT_BYTE_SPACE =>
            if rx_data = x"20" then
              mem_cmd_state <= CMD_BYTE_HEX0;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_BYTE_HEX0 =>
            if is_hex_char(rx_data) then
              mem_wdata_s(7 downto 4) <= hex_nibble(rx_data);
              mem_cmd_state <= CMD_BYTE_HEX1;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when CMD_BYTE_HEX1 =>
            if is_hex_char(rx_data) then
              mem_wdata_s(3 downto 0) <= hex_nibble(rx_data);
              mem_cmd_state <= CMD_WRITE_ASSERT;
            else
              tx_data <= x"3F";
              tx_set <= '1';
              mem_cmd_state <= CMD_IDLE;
            end if;

          when others => null;
        end case;
      end if;
    end if;
  end process;
end rtl;
