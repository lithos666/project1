import pandas as pd
import numpy as np
import joblib
from sklearn.linear_model import LogisticRegression
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import MinMaxScaler
from sklearn.metrics import accuracy_score
from micromlgen import port
import os

# ================= 配置 =================
# 只使用物理特征，坚决剔除 Time 和 Take Time！
FEATURE_COLS = ['Roll', 'Pitch', 'Yaw', 'Acceleration', 'Velocity', 'Deviation']
TARGET_COL = 'State'

def main():
    print("🚀 开始全链路重构...")

    # 1. 加载数据
    df = pd.read_csv('data/raw/Dentistry.csv') # 确保文件名对
    print(f"原始数据: {df.shape}")

    # 2. 数据清洗
    # 过滤掉不需要的列，只留物理特征
    X = df[FEATURE_COLS]
    y = df[TARGET_COL]

    # 标签映射
    label_map = {'Alert': 0, 'Level Range': 1, 'Lever Range': 1, 'Stop Range': 2}
    y = y.map(label_map)
    
    # 去除空值
    if y.isnull().any() or X.isnull().any().any():
        print("清理空值...")
        valid_idx = y.dropna().index.intersection(X.dropna().index)
        X = X.loc[valid_idx]
        y = y.loc[valid_idx]

    # 3. 归一化 (Scaler)
    scaler = MinMaxScaler()
    X_scaled = scaler.fit_transform(X)
    
    # 4. 训练模型 (Logistic Regression)
    # 使用你之前验证过的最佳参数
    model = LogisticRegression(C=78.53, max_iter=1000, random_state=42)
    model.fit(X_scaled, y)
    
    # 验证一下准确率
    acc = accuracy_score(y, model.predict(X_scaled))
    print(f"✅ 模型重新训练完成 (6个特征). 准确率: {acc*100:.2f}%")

    # 5. 导出 C++ 模型 (model.h)
    c_code = port(model, classmap={0: 'Alert', 1: 'Level', 2: 'Stop'})
    
    with open('model.h', 'w') as f:
        f.write(c_code)
    print("✅ model.h 已生成 (请复制到 Arduino 项目)")

    # 6. 打印新的 Scaler 参数 (这是给 ESP32 用的)
    print("\n" + "="*60)
    print("📋 请将以下 Scaler 参数复制到 main.ino (替换旧的):")
    print("="*60)
    
    mins = ", ".join([f"{x:.5f}" for x in scaler.data_min_])
    scales = ", ".join([f"{x:.5f}" for x in scaler.scale_])
    
    print(f"float scaler_min[6] = {{ {mins} }};")
    print(f"float scaler_scale[6] = {{ {scales} }};")
    print("="*60 + "\n")

if __name__ == "__main__":
    main()