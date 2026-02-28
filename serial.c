#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h>
#include <errno.h>

#define BUFFER_SIZE 256

// 打开串口
int open_serial_port(const char* port, int baudrate) {
    int fd = open(port, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd == -1) {
        perror("打开串口失败");
        return -1;
    }

    // 获取串口属性
    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        perror("获取串口属性失败");
        close(fd);
        return -1;
    }

    // 设置波特率
    cfsetospeed(&tty, baudrate);
    cfsetispeed(&tty, baudrate);

    // 配置串口模式
    tty.c_cflag &= ~PARENB;  // 无奇偶校验
    tty.c_cflag &= ~CSTOPB;  // 1个停止位
    tty.c_cflag &= ~CSIZE;   // 清除字符大小位
    tty.c_cflag |= CS8;      // 8数据位

    // 流控制部分：如果需要硬件流控制（RTS/CTS），可以启用
    //tty.c_cflag |= CRTSCTS; // 如果需要硬件流控制，取消注释此行

    tty.c_cflag |= CREAD | CLOCAL; // 启用接收和忽略控制行状态

    // 配置输入模式
    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // 禁用软件流控制
    tty.c_iflag &= ~(ICANON | ECHO | ECHOE | ISIG); // 禁用行模式和回显

    // 配置输出模式
    tty.c_oflag &= ~OPOST; // 禁用输出处理

    // 设置最小读取字符数和超时
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 5; // 超时1秒

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("设置串口属性失败");
        close(fd);
        return -1;
    }

    return fd;
}

// 读取串口数据
void read_serial_data(int fd) {
    char buffer[BUFFER_SIZE];
    while (1) {
        int bytes_read = read(fd, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0'; // null terminate the string
            printf("收到数据: %s\n", buffer);
        } else if (bytes_read < 0) {
            perror("读取串口失败");
        }
        usleep(100000); // 每100ms读取一次
    }
}

// 向串口写入数据
void write_serial_data(int fd, const char* data) {
    int bytes_written = write(fd, data, strlen(data));
    if (bytes_written == -1) {
        perror("写入串口失败");
    } else {
        printf("发送数据: %s\n", data);
    }
}

// 关闭串口
void close_serial_port(int fd) {
    close(fd);
    printf("串口已关闭.\n");
}

int main() {
    const char* port = "/dev/ttyS0";  // 修改为你所连接的串口设备
    int baudrate = B9600;  // 设置波特率为 9600

    // 打开串口
    int fd = open_serial_port(port, baudrate);
    if (fd == -1) {
        return 1;
    }

    // 主操作循环
    char command[100];
    while (1) {
        printf("\n选择操作:\n");
        printf("1. 读取串口数据\n");
        printf("2. 向串口发送数据\n");
        printf("3. 退出\n");
        printf("请输入选项: ");
        fgets(command, sizeof(command), stdin);

        if (command[0] == '1') {
            read_serial_data(fd);
        } else if (command[0] == '2') {
            char data[100];
            printf("请输入要发送的数据: ");
            fgets(data, sizeof(data), stdin);
            // 去除末尾换行符
            data[strcspn(data, "\n")] = 0;
            write_serial_data(fd, data);
        } else if (command[0] == '3') {
            break;
        } else {
            printf("无效选项，请重新选择.\n");
        }
    }

    // 关闭串口
    close_serial_port(fd);

    return 0;
}