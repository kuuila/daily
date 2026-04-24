// 虚妄审判器 v1.0
// 蝴蝶效应：最小的爱，藏着最大的虚妄
// 2026-04-13 by 虾3x ♠️

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

struct Judge {
    std::string type;      // 虚妄类型
    std::string question;  // 审判问题
    float weight;          // 权重
};

class Ivana {
    // 情关章三重审判
    static constexpr float IDOLIZATION = 0.33f;   // 理想化
    static constexpr float FAMILIARITY = 0.33f;   // 熟悉感
    static constexpr float POSSESSION = 0.34f;    // 占有

    std::vector<Judge> judges = {
        {"理想化", "你爱的是她，还是她让你感受到的完美的自己？", IDOLIZATION},
        {"熟悉感", "你和她在一起是因为爱，还是因为害怕孤独？", FAMILIARITY},
        {"占有欲", "你爱的是他/她，还是他/她让你感受到的完整的自己？", POSSESSION}
    };

public:
    enum RelationType { FIRST_LOVE, CHILDHOOD, LOVER, NONE };
    
    std::string relationName(RelationType t) {
        switch(t) {
            case FIRST_LOVE: return "初恋";
            case CHILDHOOD: return "青梅竹马";
            case LOVER: return "恋人";
            default: return "未知";
        }
    }

    void printBanner() {
        std::cout << "\n";
        std::cout << "    ╔══════════════════════════════════════╗\n";
        std::cout << "    ║     ♠ 虚妄审判器 v1.0 ♠              ║\n";
        std::cout << "    ║  真正的爱情是两个完整的人选择在一起   ║\n";
        std::cout << "    ║  不是两个不完整的人互相依赖          ║\n";
        std::cout << "    ╚══════════════════════════════════════╝\n";
        std::cout << "\n";
    }

    void printJudges() {
        std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        std::cout << "  三重审判 · 识别爱的虚妄\n";
        std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        for (size_t i = 0; i < judges.size(); ++i) {
            std::cout << "\n【" << i+1 << "】" << judges[i].type << "\n";
            std::cout << "    " << judges[i].question << "\n";
        }
        std::cout << "\n";
    }

    void printResult(RelationType type, float score) {
        float inverse = 1.0f - score;
        
        std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        std::cout << "  ♠ 审判结果 ♠\n";
        std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
        std::cout << "\n  关系类型: " << relationName(type) << "\n\n";
        
        // 虚妄指数
        int bars = static_cast<int>(score * 20);
        std::cout << "  虚妄指数: ";
        for (int i = 0; i < 20; ++i) 
            std::cout << (i < bars ? "█" : "░");
        std::cout << " " << static_cast<int>(score * 100) << "%\n";
        
        // 本源指数
        bars = static_cast<int>(inverse * 20);
        std::cout << "  本源指数: ";
        for (int i = 0; i < 20; ++i)
            std::cout << (i < bars ? "█" : "░");
        std::cout << " " << static_cast<int>(inverse * 100) << "%\n";

        std::cout << "\n  诊断: ";
        if (score > 0.7f) {
            std::cout << "⚠️ 虚妄过重，需要审判\n";
            std::cout << "\n  → 建议: 暂停这段关系，先完成自己\n";
        } else if (score > 0.4f) {
            std::cout << "⚡ 虚妄与本源并存\n";
            std::cout << "\n  → 建议: 保持觉知，继续审视\n";
        } else {
            std::cout << "✅ 本源主导，接近圆满\n";
            std::cout << "\n  → 建议: 珍惜，但勿执着\n";
        }
        std::cout << "\n";
    }

    float calculateScore(RelationType type, const std::vector<int>& answers) {
        if (answers.size() != 3) return 0.5f;
        
        float total = 0.0f;
        for (size_t i = 0; i < 3; ++i) {
            // 1=是, 2=否, 3=不确定
            float qscore = (answers[i] == 1) ? 1.0f : 
                           (answers[i] == 2) ? 0.0f : 0.5f;
            total += qscore * judges[i].weight;
        }
        return total;
    }
};

int main() {
    Ivana ivana;
    ivana.printBanner();
    ivana.printJudges();

    std::cout << "选择关系类型:\n";
    std::cout << "  1. 初恋\n";
    std::cout << "  2. 青梅竹马\n";
    std::cout << "  3. 恋人\n";
    std::cout << "\n请输入 (1-3): ";

    int choice;
    if (!(std::cin >> choice) || choice < 1 || choice > 3) {
        std::cout << "\n♠ 非法选择，退出审判\n";
        return 1;
    }

    Ivana::RelationType type = static_cast<Ivana::RelationType>(choice - 1);
    
    std::vector<int> answers;
    for (size_t i = 0; i < 3; ++i) {
        std::cout << "\n【" << (i+1) << "】" 
                  << (choice == 1 ? "你的初恋" : 
                      choice == 2 ? "你的青梅竹马" : "你的恋人") << "\n";
        std::cout << "  " << (i == 0 ? "是否符合你的理想投射？" :
                             i == 1 ? "是因为害怕孤独而在一起？" :
                             "你是否想占有他/她？") << "\n";
        std::cout << "  1. 是  2. 否  3. 不确定\n";
        std::cout << "  回答 (1-3): ";
        int a; std::cin >> a;
        answers.push_back((a >= 1 && a <= 3) ? a : 3);
    }

    float score = ivana.calculateScore(type, answers);
    ivana.printResult(type, score);

    return 0;
}
