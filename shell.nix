#!/usr/bin/nix-shell
{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  nativeBuildInputs =
    with pkgs; [
      # qemu
      pkgsCross.i686-embedded.buildPackages.gcc
    ]
  ;
  shellHook =
    ''
      echo 'exec ${builtins.getEnv "SHELL"}'
    ''
  ;
}
