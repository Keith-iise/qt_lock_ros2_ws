#ifndef LOCK_SCREEN_WIDGET_HPP
#define LOCK_SCREEN_WIDGET_HPP


#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QEvent>
#include <QKeyEvent>  
#include <QList>
#include <memory>
#include <string>

// ROS2 前置声明
namespace rclcpp {
class Node;
} // namespace rclcpp

#ifdef Q_OS_LINUX
typedef struct _XDisplay Display;
#endif

class LockScreenWidget : public QWidget
{
    Q_OBJECT

public:

    /**
     * @brief 锁屏窗口控件构造函数
     * @param node ROS2节点指针
     * @param correct_password 正确的解锁密码
     * @param parent 父控件
    */
    explicit LockScreenWidget(std::shared_ptr<rclcpp::Node> node, 
                              const std::string& correct_password,
                              QWidget *parent = nullptr);
    /**
     * @brief 锁屏窗口控件析构函数
    */
    ~LockScreenWidget() override;

    /**
     * @brief 创建所有屏幕的锁屏窗口
     */
    void createWindowsForAllScreens();

#ifdef Q_OS_LINUX
    /**
     * @brief 尝试获取键盘控制权
     */
    void tryGrabKeyboard();

    /**
     * @brief 释放键盘控制权
     */
    void releaseKeyboard();
#endif

signals:
    /**
     * @brief 解锁请求信号
     */
    void unlockRequested();

private slots:
    /**
     * @brief 解锁按钮点击事件处理函数
     */
    void onUnlockClicked();

protected:
    /**
     * @brief 事件处理函数
     * @param event 事件对象指针
     * @return 处理结果
    */
    bool event(QEvent *event) override;

private:
    /**
     * @brief 初始化界面
     */
    void initUI();

    /**
     * @brief 初始化定时器
     */
    void initTimers();
    

    std::shared_ptr<rclcpp::Node> node_;
    QLineEdit* passwordEdit = nullptr;
    QPushButton* unlockButton = nullptr;
    QLabel* errorLabel = nullptr;
    QList<QWidget*> secondaryWindows_;
    QTimer* focusGuardTimer = nullptr;
    std::string correct_password_;

#ifdef Q_OS_LINUX
    QTimer* grabTimer = nullptr;
    bool keyboard_grabbed_ = false;
    Display* x11_display_ = nullptr;
#endif
};

#endif // LOCK_SCREEN_WIDGET_HPP
