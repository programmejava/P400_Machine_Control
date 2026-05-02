/**
 *  @breif  需要脱机下载器编程的数据长度
 */
#define PROGRAM_LENGTH  36

/**
 *  @breif  需要脱机下载器编程的数据保存到program_data数组中
 *  @note   数组长度与脱机下载器上位机配置的烧录长度保持一致
 */
char program_data[PROGRAM_LENGTH] = {0};

int my_algorithm(unsigned int param_0,
                 unsigned int param_1,
                 unsigned int param_2);
/**
 *  @breif  脱机下载器调用用户自定义算法的入口
 *  @param  param_0, 脱机下载器根据用户在配置软件上的配置提供的参数
 *  @param  param_1, 脱机下载器根据用户在配置软件上的配置提供的参数
 *  @param  param_2, 脱机下载器根据用户在配置软件上的配置提供的参数
 *  @param  param_3, 脱机下载器根据用户在配置软件上的配置提供的参数
 *  @retval 0, 算法执行成功; -1, 算法执行出错
*/
int syscall(unsigned int param_0,
            unsigned int param_1,
            unsigned int param_2,
            unsigned int param_3)
{
   return my_algorithm(param_0, param_1, param_2);
}

/**
 *  @breif  用户自定义的算法demo, 由syscall()调用
 *  @note   此部分由用户自由发挥，此处仅给出简单的示例方便理解，
 *          实际应用时用户结合自己的需求来实现各种各样的算法
*/
int my_algorithm(unsigned int param_0,
                 unsigned int param_1,
                 unsigned int param_2)
{
    /* 定义一个指针指向STM32F1系列UID的实际地址用于参与后面的运算 */
    unsigned int *p_uid     = (unsigned int*)0x1FFFF7E8;
    unsigned int *p_data    = (unsigned int*)program_data;
    
    /** @note 以下运算非常简单，只是用来测试自定义算法功能，方便观察 */
    /* 前12字节保存UID */
    p_data[0] = p_uid[0];
    p_data[1] = p_uid[1];
    p_data[2] = p_uid[2];
    
    /* 第13~24字节保存脱机下载器给的参数0~2 */
    p_data[3] = param_0;
    p_data[4] = param_1;
    p_data[5] = param_2;
    
    /* 第25~36字节保存脱机下载器给的参数0~2与UID的运算结果 */
    p_data[6] = param_0 ^ p_uid[0];
    p_data[7] = param_1 + p_uid[1];
    p_data[8] = param_2 - p_uid[2];
    
    return 0;
}
