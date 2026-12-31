# BlockTypeSupportsBasicCpp

Plugin of the engine of PySysLink that loads and executes the libraries of C++ blocks, such as [the basic ones](https://github.com/PySysLink/BlockLibrariesBasicBlocksBasicCpp).

It is part of [PySysLink](https://github.com/PySysLink), an open source framework for the simulation of dynamic systems, and it is installed with [PySysLinkBaseBundle](https://github.com/PySysLink/PySysLinkBaseBundle). To use it, see the [installation](https://pysyslink.readthedocs.io/en/latest/installation.html), and [Creating blocks](https://pysyslink.readthedocs.io/en/latest/creating_blocks.html#c-block-library) to write your own library.

This page is for the developers of this repository.

## How it works

- `RegisterBlockFactories.cpp` registers the block type `BasicCpp` in the engine.
- `BlockLibrariesPluginLoader` searches the files `libBlockLibraries*BasicCpp*.so` in the folder of the option `BasicCppSupport/libraryPluginPath` and in its subfolders, and calls the function `RegisterBasicCppFactories` of each one. The library adds its implementation of `IBasicCppBlockFactory` to the registry.
- `BlockFactoryCpp` finds the library that has the `BlockClass` of each block, and asks it to create the block.
- `SimulationBlockCpp` and `SimulationBlockCppWithContinuousStates` are the base classes of the blocks. They have the ports, and convert the signals to the types of C++.

## Building and testing

The simplest way is to build all the components together, with [PySysLinkBaseBundle](https://github.com/PySysLink/PySysLinkBaseBundle#building-from-the-sources). To build only this one, PySysLinkBase has to be installed:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
sudo cmake --install build
```

## License

[GNU General Public License, version 3](LICENSE), with the [PySysLink Plugin Exception](PLUGIN_EXCEPTION.md): the plugins that
add blocks to PySysLink can have any license, also a proprietary one.
