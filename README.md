# nct

```text
                    ..
     .@@@.        .@@@@
     *@@@@%     .%@@@@@.
    .@@@@@@@@@@@@@@@@@@%
   .@@@@@@@@@@@@@@@@@@@*    | nct
  .@@@@@@@@@@@@@@@@@@@@@
  %@@@@@@@@@@@@@@@@@@@@@@
 .@@@*%%%%%*@@@@%%%%%@@@@%  | A small C wrapper of the common
 %@@@.......%@@%.......@@%  | nix commands for lazy NixOS users
 %@@..%@@@*..@@..%@@*..%@%
 .@@@..%*...*@@...%@...%@%
 .%@@%......@@@%.......@@.
  .%@@@@@@@@@@@@@@*@@@@@%
     %@@@@@@@@@@@@@@@@.
      .%@@@@@@@@%%%%.
```

## Description 

NCT (NixOS Command Tool) is a small C wrapper of the common NixOS commands for lazy
NixOS users or people who forget stuff easily.

It is also my first public C project! :D

## Installation

You need GNU make and git.

```sh
git clone https://github.com/skoshic/nct
cd nct
sudo make install
# optionally, remove the dir
cd .. && rm -rf nct
```

## Usage

Commands:
- `nct help` or `nct h`: show commands
- `nct`: opens TUI config
- `nct e` or `nct edit`: opens /etc/nixos/configuration.nix with your prefered su tool and text editor
- `nct u` or `nct upgrade`: previews changes and then, gated behind a y/N prompt, installs them with prefered su tool
- `nct sh` `nct shell`: open shell with given pkgs
- `nct s` or `nct search`: search nixpkgs

## Configuration

You can use the command itself with no sub commands to open the config TUI.
Or edit the file `~/.config/nct/config` with this syntax:

```config
editor=nano|nvim|custom
su=doas|sudo|custom
flakes=yes|no
```

## License

MIT © 2026 Skoshic. See [LICENSE](LICENSE) for details.
