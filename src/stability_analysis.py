import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt
import os

def analyze_stability(file_path):
    """
    分析操作平稳性，并生成可视化报告
    """
    print("正在进行平稳性分析 (Stability Analysis)...")
    
    # 1. 加载数据
    if not os.path.exists(file_path):
        print(f"Error: 文件未找到 {file_path}")
        return
        
    df = pd.read_csv(file_path)
    
    # 2. 筛选数据：只看 'Level Range' (有效操作期间)
    # 我们不关心他在休息或犯错时的手抖，只关心他在试图做对时的稳定性
    valid_data = df[df['State'].isin(['Level Range', 'Lever Range'])].copy()
    
    if valid_data.empty:
        print("警告: 数据集中没有 'Level Range' 数据")
        return

    # 3. 计算每个学生的稳定性指标
    # GroupBy ID
    metrics = valid_data.groupby('ID').agg({
        'Acceleration': ['mean', 'std'], # 加速度均值(震颤程度)和标准差(不稳定性)
        'Deviation': 'mean',             # 平均偏差角度
        'Take Time': 'sum'               # 总有效操作时长
    }).reset_index()
    
    # 展平列名
    metrics.columns = ['ID', 'Avg_Tremor', 'Tremor_Variability', 'Avg_Deviation', 'Total_Time']
    
    # 4. 定义评分标准 (越低越好)
    # 简单的归一化评分
    metrics = metrics.sort_values('Avg_Tremor')
    
    print("\n🏆 Top 5 最稳健学生 (Most Stable Hands):")
    print(metrics[['ID', 'Avg_Tremor', 'Avg_Deviation']].head(5).to_string(index=False))
    
    print("\n⚠️ Bottom 5 需改进学生 (Needs Improvement):")
    print(metrics[['ID', 'Avg_Tremor', 'Avg_Deviation']].tail(5).to_string(index=False))
    
    # 5. 可视化：手抖 vs 角度偏差
    plt.figure(figsize=(10, 6))
    sns.regplot(x='Avg_Tremor', y='Avg_Deviation', data=metrics, 
                scatter_kws={'alpha':0.6}, line_kws={'color':'red'})
    
    # 标注表现最好和最差的学生ID
    top_student = metrics.iloc[0]
    worst_student = metrics.iloc[-1]
    
    plt.text(top_student['Avg_Tremor'], top_student['Avg_Deviation'], 
             f" Best: ID {int(top_student['ID'])}", fontsize=10, color='green', fontweight='bold')
    plt.text(worst_student['Avg_Tremor'], worst_student['Avg_Deviation'], 
             f" Needs Work: ID {int(worst_student['ID'])}", fontsize=10, color='red', fontweight='bold')
             
    plt.title('Stability Impact: Hand Tremor vs. Angle Deviation')
    plt.xlabel('Hand Tremor (Avg Acceleration in m/s^2)')
    plt.ylabel('Angle Error (Avg Deviation in degrees)')
    plt.grid(True, alpha=0.3)
    
    output_img = '../reports/figures/stability_correlation.png'
    os.makedirs(os.path.dirname(output_img), exist_ok=True)
    plt.savefig(output_img)
    print(f"\n可视化报告已保存至: {output_img}")
    plt.show()

if __name__ == "__main__":
    # 假设你在 src 目录下运行
    analyze_stability('../data/raw/Dentistry.csv')