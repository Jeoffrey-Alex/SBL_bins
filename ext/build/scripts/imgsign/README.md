sbl_sign.py 提供生成 sbl 镜像文件签名加密以及打包的功能，可以使用 sbl_sign.py -h 查看帮助信息，其中 -cap 和 -flash 接收 flash 相关参数。-flash 的参数会覆盖 -cap 的参数，-flash 可以为空。-partitions 可传入平台分区表 JSON，脚本会优先从 rtos/rtos_a/rtos_b 分区计算 header 中 autosar 在 flash 中的地址；不传时保留脚本内默认地址。
因为flash种类有很多，所以需要通过 -flash 参数指定，目前支持：nor、nand、hyper，单线、4线、8线等参数，具体参数和含义见 build/scripts/flash_config/example.yaml。
