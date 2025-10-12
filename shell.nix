#!/usr/bin/nix-shell
{ pkgs ? import <nixpkgs> {}, self }:

pkgs.mkShell {
	nativeBuildInputs =
		with pkgs; [
			pkgsCross.i686-embedded.buildPackages.gcc
			cmake
			ninja
			genimage
			qemu
			(python3.withPackages (ps: with ps; [ pypng ]))
		];
	shellHook =
		''
			export CMAKE_TOOLCHAIN_FILE="${self.outPath}/cmake/i686-elf-toolchain.cmake"
		'';
}
