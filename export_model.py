import joblib
from micromlgen import port
import os

# 1. 加载训练好的模型和 Scaler
# 建议先用 Logistic Regression 或 SVM，因为它们生成的 C++ 代码非常小，适合 ESP32
model_path = './models/logistic_regression.pkl'  
scaler_path = './models/scaler.pkl'

print(f"正在加载模型: {model_path}")
model = joblib.load(model_path)
scaler = joblib.load(scaler_path)

# 2. 导出模型为 C++ 代码
# classmap 对应你的标签：0=Alert, 1=Level, 2=Stop
c_code = port(model, classmap={0: 'Alert', 1: 'Level', 2: 'Stop'})

# 3. 获取归一化参数 (Min 和 Scale)
# ESP32 没有 sklearn，我们需要手动做 (x - min) * scale
print("\n请复制以下 Scaler 参数到你的 Arduino 代码中:")
print("-" * 30)
print(f"float scaler_min[] = {{ {', '.join(map(str, scaler.data_min_))} }};")
print(f"float scaler_scale[] = {{ {', '.join(map(str, scaler.scale_))} }};")
print("-" * 30)

# 4. 保存为 .h 头文件
output_file = './firmware/model.h'
# 确保目录存在
os.makedirs(os.path.dirname(output_file), exist_ok=True)

with open(output_file, 'w') as f:
    f.write(c_code)

print(f"\n✅ 模型已转换为 C++ 代码并保存至: {output_file}")