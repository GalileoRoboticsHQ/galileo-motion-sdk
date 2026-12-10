package com.galileo.robot.sdk;

/** galileo robot SDK 运行时异常 */
public class GalileoSdkException extends RuntimeException {
    public GalileoSdkException(String message) {
        super(message);
    }

    public GalileoSdkException(String message, Throwable cause) {
        super(message, cause);
    }
}
