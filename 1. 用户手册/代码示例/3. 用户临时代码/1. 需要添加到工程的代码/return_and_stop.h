#ifndef __RETURN_AND_STOP
#define __RETURN_AND_STOP

/** @breif  返回临时代码执行结果并停止运行
 *  @note   在用户临时代码执行完毕时，最后调用此函数退出
 *  @param  err_code, 临时代码执行结果
 *          @arg    0, 临时代码执行成功；
 *          @arg    非0，临时代码执行错误，用户可自定义error code返回，
 *          脱机下载器会在执行完毕后显示临时代码返回的error code
 *  @param  err_desc, 临时代码执行结果字符串描述(需为UTF-8编码)，
 *          脱机下载器将在error code不为0时显示该字符提醒用户
 *          字符串长度超过16字节将截取前面部分显示
 *  @retval none
*/
extern void Return_and_Stop(int err_code, const char *err_desc);

#endif
