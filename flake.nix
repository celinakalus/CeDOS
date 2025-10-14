{
	inputs = {
		nixpkgs.url = "github:NixOS/nixpkgs/2d2a9ddbe3f2c00747398f3dc9b05f7f2ebb0f53"; # nixpkgs-unstable as of 2024-10-31T18:10+01:00
	};

	outputs = { self, nixpkgs }@inputs:
		let
			system = "x86_64-linux";
			pkgs = nixpkgs.legacyPackages.${system};
			dependencies = with pkgs; [
					pkgsCross.i686-embedded.buildPackages.gcc
					cmake
					ninja
					genimage
					qemu
					mdbook
					(python3.withPackages (ps: with ps; [ pypng ]))
				];

		in {
			devShells.${system}.default =
				pkgs.mkShell {
					nativeBuildInputs = dependencies;
					shellHook =
						''
						export CMAKE_TOOLCHAIN_FILE="${self.outPath}/cmake/i686-elf-toolchain.cmake"
						'';
				};

			packages.${system}.docker = pkgs.dockerTools.buildImage {
					name = "cedos-docker";
					copyToRoot = pkgs.buildEnv {
						name = "cedos-docker-root";
						paths = dependencies;
					};
				};
		};
}
