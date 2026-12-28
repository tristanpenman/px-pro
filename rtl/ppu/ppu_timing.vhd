package ppu_timing is
  constant h_visible     : integer := 640;
  constant h_front_porch : integer := 16;
  constant h_sync_width  : integer := 96;
  constant h_back_porch  : integer := 48;
  constant h_total       : integer := h_visible + h_front_porch + h_sync_width + h_back_porch;

  constant v_visible     : integer := 480;
  constant v_front_porch : integer := 10;
  constant v_sync_width  : integer := 2;
  constant v_back_porch  : integer := 33;
  constant v_total       : integer := v_visible + v_front_porch + v_sync_width + v_back_porch;
end package ppu_timing;
