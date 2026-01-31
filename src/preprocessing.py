import pandas as pd
from sklearn.preprocessing import MinMaxScaler, LabelEncoder

def preprocess_data(df, is_training=True):
    """
    特征选择、标签映射和归一化
    """
    # 1. 特征选择 (Feature Selection)
    feature_cols = ['Roll', 'Pitch', 'Yaw', 'Acceleration', 'Velocity', 'Deviation', 'Time_Seconds', 'Take Time']
    target_col = 'State'
    
    # 确保列存在
    available_features = [c for c in feature_cols if c in df.columns]
    X = df[available_features]
    
    y = None
    if target_col in df.columns:
        y = df[target_col]
        
        # 2. 标签编码 (Categorical Encoding)
        # Class 0: Alert, Class 1: Lever/Level Range, Class 2: Stop Range
        label_map = {
            'Alert': 0,
            'Level Range': 1,
            'Lever Range': 1,
            'Stop Range': 2
        }
        y = y.map(label_map)
        
        # 移除无效标签
        if y.isnull().any():
            print(f"[Warning] Dropping {y.isnull().sum()} rows with undefined labels.")
            valid_idx = y.dropna().index
            X = X.loc[valid_idx]
            y = y.loc[valid_idx]
    
    # 3. 数据归一化 (Normalization)
    # 注意：在生产环境中，应该保存并加载 scaler，而不是重新 fit
    # 这里为了简化训练流程，每次训练重新 fit
    scaler = MinMaxScaler()
    X_scaled = pd.DataFrame(scaler.fit_transform(X), columns=X.columns)
    
    return X_scaled, y, scaler