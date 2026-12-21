{
  description = "nix-tool flake.nix";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs = {
    self,
    nixpkgs,
    ...
  }: let
    system = "x86_64-linux";
  in {
    devShells."${system}".default = let
      pkgs = import nixpkgs {inherit system;};
    in
      pkgs.mkShell {
        packages = with pkgs; [
          git
          bear
          ncurses
        ];

        nativeBuildInputs = [
          pkgs.gcc
          pkgs.gnumake
          pkgs.pkg-config
          pkgs.ncurses
        ];

        buildInputs = [pkgs.ncurses];
      };
  };
}
