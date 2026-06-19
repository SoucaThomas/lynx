{
  # Lynx FC reproducible toolchain.
  #
  # Why a flake: the firmware must build bit-for-bit the same on any machine and
  # in CI. Pinning nixpkgs pins arm-none-eabi-gcc, make, openocd and python3
  # (libopencm3's vector-table generator needs python3) to exact versions.
  description = "Lynx fixed-wing UAV flight controller - bare-metal STM32F411 toolchain";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-24.05";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
      in
      {
        devShells.default = pkgs.mkShell {
          # gcc-arm-embedded is the ARM-maintained arm-none-eabi GCC (with newlib).
          # openocd flashes/debugs over the ST-Link v2 (no separate stlink pkg
          # needed; it is also unsupported on aarch64-darwin).
          # python3 is required by libopencm3's `scripts/irq2nvic_h` codegen step.
          # clang-tools provides clang-format (pinned via the flake so `make
          # format` is reproducible) and the clangd used for IDE indexing.
          # tio is the serial monitor for the debug UART (`make flashtio`); it
          # auto-reconnects across reflashes.
          packages = with pkgs; [
            gcc-arm-embedded
            gnumake
            openocd
            python3
            clang-tools
            tio
          ];

          shellHook = ''
            echo "Lynx FC dev shell"
            echo "  $(arm-none-eabi-gcc --version | head -n1)"
            echo "  make            - build firmware (build/lynx.elf, .bin, .hex)"
            echo "  make flash       - flash via OpenOCD + ST-Link v2"
            echo "  make flashtio    - flash, then open the tio serial monitor"
            echo "  make debug       - start OpenOCD GDB server"
            echo "  make format      - clang-format src/ in place"
          '';
        };
      });
}
