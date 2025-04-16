## CASTEST oCASatpg v1.0   

The oCASatpg is developed by `CASTEST`(中科鉴芯) and `Institute of Computing Technology, Chinese Academy of Sciences`(中国科学院计算技术研究所). 

It contains a fault simulator and an ATPG core. It supports combinational or fully scanned circuit.

The circuit file is a *specific defined file type*. It is transformed from netlist verilog file.

If you have any questions about the oCASatpg, or if you want to transform your netlist verilog file to the supported file type of oCASatpg, please contact `liwenjie@castest.com.cn`, or if you have any questions about ATPG code in oCASatpg, please contact `wanghui@castest.com.cn`.

If you want to know more about the commercial version of ATPG, which has much better performance than the open source version, please contact  `yejing@castest.com.cn`


## Directory   
**src**

  source code

**test**

  functional test code

**thirdparty**

  third-party open source libraries

**example**

  test cases including input data of some *ITC'99* and *ISCAS'89* benchmarks

## Enviroment
```
Linux
C++ 17
```


## Build
```shell
cd oCASatpg
mkdir build
cd build
cmake ..
make
```


## Example
run in `terminal`
```shell
./build/test/TestATPG ./example/data/s27/s27_primitives.vy ./example/data/s27/s27_cells.vy ./example/data/s27/s27.ictest.spf ./example/data/s27/out
```


## License
SPDX-License-Identifier: LGPL-v3
