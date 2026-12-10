# galileo robot SDK consumer proguard rules
# JNI 通过 native 方法名绑定，禁止混淆相关类
-keep class com.galileo.robot.sdk.** { *; }
