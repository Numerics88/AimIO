set -x

# Create build directory
mkdir build
cd build
BUILD_CONFIG=Release

# Platform specifics
declare -a CMAKE_PLATFORM_FLAGS
case $(uname | tr '[:upper:]' '[:lower:]') in
  linux*)
    CMAKE_PLATFORM_FLAGS+=(-DCMAKE_INSTALL_RPATH:PATH="${PREFIX}/lib")
    ;;
  darwin*)
		# The Conda compiler already adds the host library RPATH on macOS.
		CMAKE_PLATFORM_FLAGS+=(-DCMAKE_OSX_SYSROOT="${CONDA_BUILD_SYSROOT}")

		# Let ctest find host libraries and the build-time GoogleTest libraries.
		export DYLD_FALLBACK_LIBRARY_PATH="${PREFIX}/lib:${BUILD_PREFIX}/lib${DYLD_FALLBACK_LIBRARY_PATH:+:${DYLD_FALLBACK_LIBRARY_PATH}}"
    ;;
  *)
esac

# CMake
cmake .. \
	-G "Ninja" \
	-DCMAKE_BUILD_TYPE=$BUILD_CONFIG \
	-DCMAKE_PREFIX_PATH:PATH="${PREFIX}" \
	-DCMAKE_INSTALL_PREFIX:PATH="${PREFIX}" \
	-DBOOST_ROOT:PATH="${PREFIX}" \
	-DBUILD_SHARED_LIBS:BOOL=ON \
	-DENABLE_TESTING:BOOL=ON \
	"${CMAKE_PLATFORM_FLAGS[@]}"

# Compile and install
ninja install -v

# Run tests
ctest -V
