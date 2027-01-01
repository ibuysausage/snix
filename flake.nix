{
  description = "Flake for snix :)";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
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
          pkgs.inih
        ];

        buildInputs = [
          pkgs.ncurses
          pkgs.inih
        ];
      };
  };
}
