# Fantech Venom II VX8 Mouse Utilities for Linux
![](https://img.shields.io/badge/jank_inside-brown) ![](https://img.shields.io/badge/works_on-my_machine-green)

This is a mouse configuration tools for the [A704](https://instant-sys.com/uploads/pdf/norm/SPEC/A704C_SPEC_EN.V1.01.pdf)/[A704F](https://instant-sys.com/uploads/pdf/norm/SPEC/A704F_SPEC_EN.V1.00.pdf) Gaming Mouse IC by Instant Microelectronics.  

Configurable items including custom button bindings, change speed of breathing light and DPI configuration.  

<table>
    <tr>
        <td><img src="./assets/1.png"></td>
        <td><img src="./assets/2.png"></td>
        <td><img src="./assets/3.png"></td>
    </tr>
</table>

Vendor IDs/Product IDs:
- `18f8:1286` (A704F)
- `30fa:1701` (A704/Venom II VX8)
All the observed details can be found in [SPECS.md](./SPECS.md)

This repository is based on https://github.com/AmberIsFrozen/Instant-A704F-Mouse-Utilities
Credit to AmberIsFrozen

## Installation & Usage
**For Debian-based users:**
- Download the deb from the [release page](https://github.com/criespy/FantechVenomII-VX8/releases/) and install it.


**Note:**
The **Side Button A** and **Side Button B** is intentionally named ambigiously as their meaning may not be the same on some mouse models (A means forward button and B means backward button, however some mouse model have it the other way around). You will have to do some basic testing to figure that out for your own mouse.

### Flags
`--apply` - Apply settings to the mouse unattendedly without launching a GUI (As the mouse does not store settings persistently)  
`--daemon` - Start a background daemon, this is required to handle key input functionalities.

A common setup is to add an autostart entry with the program argument `--apply --daemon` so that it applies the mouse settings on startup and run persistently in the background.

## Build from Source
```
git clone https://github.com/criespy/FantechVenomII-VX8
cd FantechVenomII-VX8
mkdir build
cd build
cmake ..
make
```

To install:
```
make install
```
or just intall the deb package from release page

## License
This project is licensed under the MIT License.
