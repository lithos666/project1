import os
import joblib
import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LogisticRegression
from sklearn.ensemble import RandomForestClassifier
from sklearn.svm import SVC
from sklearn.metrics import classification_report, accuracy_score

# 导入自定义模块
try:
    from src.data_loader import load_dataset
    from src.preprocessing import preprocess_data
    from src.visualization import plot_confusion_matrix
except ImportError:
    from data_loader import load_dataset
    from preprocessing import preprocess_data
    from visualization import plot_confusion_matrix

# ==========================================
# 新增：平稳性分析函数
# ==========================================
def run_stability_analysis(df, output_dir):
    """
    运行手部平稳性分析，并生成相关性报告
    """
    print("\n" + "="*40)
    print("🔬 Running Stability & Dexterity Analysis...")
    print("="*40)
    
    # 1. 筛选有效操作数据 (Level Range)
    # 只有当学生做对动作时，分析他的手稳不稳才有意义
    valid_data = df[df['State'].isin(['Level Range', 'Lever Range', 1])].copy()
    
    if valid_data.empty:
        print("Warning: No valid 'Level Range' data found for stability analysis.")
        return

    # 2. 计算每个 ID 的指标
    metrics = valid_data.groupby('ID').agg({
        'Acceleration': 'mean',  # 平均加速度 (代表震颤/抖动)
        'Deviation': 'mean'      # 平均偏差角度
    }).reset_index()
    
    metrics.columns = ['ID', 'Instability_Score', 'Avg_Deviation']
    
    # 3. 打印 Top/Bottom 榜单
    metrics = metrics.sort_values('Instability_Score')
    print("\n🏆 Top 3 Most Stable Hands (Lowest Acceleration):")
    print(metrics.head(3).to_string(index=False))
    
    print("\n⚠️ Bottom 3 Least Stable Hands (Highest Acceleration):")
    print(metrics.tail(3).to_string(index=False))
    
    # 4. 绘制并保存相关性图表
    plt.figure(figsize=(10, 6))
    sns.regplot(x='Instability_Score', y='Avg_Deviation', data=metrics, 
                scatter_kws={'alpha':0.6}, line_kws={'color':'red'})
    
    plt.title('Stability Analysis: Hand Tremor vs. Accuracy')
    plt.xlabel('Instability Score (Avg Acceleration)')
    plt.ylabel('Average Deviation (Degrees)')
    plt.grid(True, alpha=0.3)
    
    save_path = os.path.join(output_dir, 'stability_analysis.png')
    plt.savefig(save_path)
    print(f"\n📈 Stability report saved to: {save_path}")
    # plt.show() # 如果是在服务器运行，建议注释掉


def main():
    # ================= 配置路径 =================
    BASE_DIR = os.path.dirname(os.path.abspath(__file__))
    DATA_PATH = os.path.join(BASE_DIR, '../data/raw/Dentistry.csv')
    MODEL_DIR = os.path.join(BASE_DIR, '../models')
    REPORT_DIR = os.path.join(BASE_DIR, '../reports/figures') # 新增报告目录
    
    if not os.path.exists(MODEL_DIR):
        os.makedirs(MODEL_DIR)
    if not os.path.exists(REPORT_DIR):
        os.makedirs(REPORT_DIR)

    # ================= 1. 加载与预处理 =================
    print("Step 1: Loading and Preprocessing...")
    
    # 注意：这里我们需要保留一份原始数据用于平稳性分析（包含 ID 列）
    raw_df_with_id = load_dataset(DATA_PATH) 
    
    # 预处理用于训练的数据 (会去掉 ID 列，只留特征)
    X, y, scaler = preprocess_data(raw_df_with_id)
    
    # 划分数据集
    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.20, random_state=42, stratify=y
    )
    
    # ================= 2. 定义模型 =================
    models = {
        "logistic_regression": LogisticRegression(
            C=78.53, penalty='l2', solver='lbfgs', max_iter=1000, random_state=42
        ),
        "random_forest": RandomForestClassifier(
            n_estimators=221, max_depth=24, min_samples_split=8, 
            min_samples_leaf=8, max_features=0.966, random_state=42
        ),
        "svm_linear": SVC(
            kernel='linear', C=21.37, class_weight='balanced', probability=True, random_state=42
        )
    }

    # ================= 3. 训练循环 =================
    print(f"Step 2: Training {len(models)} models...")
    
    for name, model in models.items():
        print(f"\nTraining {name}...")
        model.fit(X_train, y_train)
        
        y_pred = model.predict(X_test)
        acc = accuracy_score(y_test, y_pred)
        
        print(f"✅ {name} Accuracy: {acc:.4f}")
        print(classification_report(y_test, y_pred, target_names=['Alert', 'Level', 'Stop']))
        
        # 可视化
        plot_confusion_matrix(y_test, y_pred, name)
        
        # 保存模型
        joblib.dump(model, os.path.join(MODEL_DIR, f"{name}.pkl"))

    # 保存 Scaler
    joblib.dump(scaler, os.path.join(MODEL_DIR, "scaler.pkl"))
    
    # ================= 4. 新增：执行平稳性分析 =================
    # 使用包含 ID 的原始数据进行分析
    run_stability_analysis(raw_df_with_id, REPORT_DIR)
    
    print("\nTraining Pipeline & Stability Analysis Completed Successfully.")

if __name__ == "__main__":
    main()