import pandas as pd
import os

def parse_custom_time(time_str):
    """
    解析 'H:M:S:MS' 格式 (例如 0:00:17:875) 为秒数 (float)
    """
    try:
        parts = time_str.split(':')
        if len(parts) == 4:
            h, m, s, ms = map(int, parts)
            return h * 3600 + m * 60 + s + ms / 1000.0
        return 0.0
    except:
        return 0.0

def load_dataset(filepath):
    """
    加载原始 CSV 数据并进行初步的时间列处理
    """
    if not os.path.exists(filepath):
        raise FileNotFoundError(f"Dataset not found at {filepath}")
        
    print(f"[Info] Loading dataset from {filepath}...")
    df = pd.read_csv(filepath)
    
    # 转换时间列
    if 'Time' in df.columns:
        df['Time_Seconds'] = df['Time'].apply(parse_custom_time)
        
    return df