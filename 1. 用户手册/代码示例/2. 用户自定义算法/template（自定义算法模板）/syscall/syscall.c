/**
 *  @breif  需要脱机下载器编程的数据长度
 */
#define PROGRAM_LENGTH  36

/**
 *  @breif  需要脱机下载器编程的数据保存到program_data数组中
 *  @note   数组长度与脱机下载器上位机配置的烧录长度保持一致
 */
char program_data[PROGRAM_LENGTH] = {0};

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
    /** 
     *  @todo   在此处调用由用户自定义的算法，并返回算法执行成功或失败的状态
     */
    
    return 0;
}

