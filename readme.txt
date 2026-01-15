1. 安装同版本的 SimpleLink CC2640R2 SDK - 5.30.00.03/ BLE5-Stack

2. CCS：File → Import → Code Composer Studio → Existing CCS Projects

3. 一次性导入两个工程：simple_peripheral 和 ble5_simple_peripheral_cc2640r2lp_stack_library

4. 先 build stack，再 build app（通常会自动按依赖顺序来）