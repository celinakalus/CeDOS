#!/usr/bin/nix-shell
{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
	nativeBuildInputs =
		with pkgs; [
			pkgsCross.i686-embedded.buildPackages.gcc
			cmake
			ninja
			genimage
			qemu
		];
	shellHook =
		''
			export CMAKE_TOOLCHAIN_FILE="$PWD/cmake/i686-elf-toolchain.cmake"
		'';
}
