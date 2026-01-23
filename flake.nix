{
	inputs = {
		nixpkgs.url = "github:NixOS/nixpkgs/2d2a9ddbe3f2c00747398f3dc9b05f7f2ebb0f53"; # nixpkgs-unstable as of 2024-10-31T18:10+01:00
	};

	outputs = { self, nixpkgs }@inputs:
		let
			system = "x86_64-linux";
			pkgs = nixpkgs.legacyPackages.${system};
			stdenv = pkgs.stdenv;
			dependencies = with pkgs; [
					pkgsCross.i686-embedded.buildPackages.gcc
					cmake
					ninja
					genimage
					qemu
					doxygen
					dosfstools
					mtools
					gdb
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

			packages.${system} = {
				docker =
					pkgs.dockerTools.buildImage {
						name = "cedos-docker";
						copyToRoot = pkgs.buildEnv {
							name = "cedos-docker-root";
							paths = dependencies;
						};
					};

				cedos =
					stdenv.mkDerivation {
						pname = "CeDOS";
						version = "0.1";
						src = ./.;
						nativeBuildInputs = dependencies;
						configurePhase =
							''
								echo ${self.outPath}
								ls ${self.outPath}
								export CMAKE_TOOLCHAIN_FILE="${self.outPath}/cmake/i686-elf-toolchain.cmake"
								${pkgs.cmake}/bin/cmake -GNinja -B"$out" .
							'';
						buildPhase =
							''
								${pkgs.ninja}/bin/ninja -C "$out"
							'';
						installPhase =
							''
								cp $out/images/cedos.img $out
							'';
					};

				default = self.packages."${system}".cedos;
			};

			apps."${system}" = {
				qemu = {
					type = "app";
					program = "${self.packages."${system}".cedos}/run.sh";
				};

				default = self.apps."${system}".qemu;
			};
		};
}
