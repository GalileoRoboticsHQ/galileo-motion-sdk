import { defineConfig } from 'vitepress'

export default defineConfig({
  base: '/galileo-motion-sdk/',
  lastUpdated: true,
  cleanUrls: true,

  head: [
    ['meta', { name: 'theme-color', content: '#3b82f6' }]
  ],

  themeConfig: {
    socialLinks: [
      { icon: 'github', link: 'https://github.com/GalileoRoboticsHQ/galileo-motion-sdk' }
    ],
    search: {
      provider: 'local',
      options: {
        locales: {
          root: {
            translations: {
              button: { buttonText: '搜索文档', buttonAriaLabel: '搜索文档' },
              modal: {
                noResultsText: '未找到相关内容',
                resetButtonTitle: '清除查询条件',
                footer: { selectText: '选择', navigateText: '切换', closeText: '关闭' }
              }
            }
          }
        }
      }
    }
  },

  locales: {
    root: {
      label: '简体中文',
      lang: 'zh-CN',
      title: 'Galileo Motion SDK',
      description: 'Galileo 机器人高层运动控制与状态遥测开发工具包（C++ / ROS 2 / Android）',
      themeConfig: {
        nav: [
          { text: '开发指南', link: '/guide/getting-started' },
          { text: 'API 参考', link: '/api/cpp-sport-client' },
          { text: '策略与错误码', link: '/api/policies-and-errors' },
          { text: 'v1.6.5', link: 'https://github.com/GalileoRoboticsHQ/galileo-motion-sdk/releases/tag/v1.6.5' }
        ],
        sidebar: {
          '/guide/': [
            {
              text: '开发指南',
              items: [
                { text: '快速开始', link: '/guide/getting-started' },
                { text: '架构、控制权仲裁与内置心跳', link: '/guide/architecture' },
                { text: 'ROS 2 桥接指南', link: '/guide/ros2-bridge' }
              ]
            },
            {
              text: 'API 参考',
              items: [
                { text: 'C++ SportClient', link: '/api/cpp-sport-client' },
                { text: 'C++ RobotStateClient', link: '/api/cpp-robot-state-client' },
                { text: 'Android Java SDK', link: '/api/android-sdk' },
                { text: '状态数据模型', link: '/api/data-models' },
                { text: '机型、策略码、错误码与版本说明', link: '/api/policies-and-errors' }
              ]
            }
          ],
          '/api/': [
            {
              text: 'API 参考',
              items: [
                { text: 'C++ SportClient（运动控制）', link: '/api/cpp-sport-client' },
                { text: 'C++ RobotStateClient（状态查询）', link: '/api/cpp-robot-state-client' },
                { text: 'Android Java SDK', link: '/api/android-sdk' },
                { text: '状态数据模型（LCM / Java）', link: '/api/data-models' },
                { text: '机型、策略码、错误码与版本说明', link: '/api/policies-and-errors' }
              ]
            },
            {
              text: '开发指南',
              items: [
                { text: '快速开始', link: '/guide/getting-started' },
                { text: '架构、控制权仲裁与内置心跳', link: '/guide/architecture' },
                { text: 'ROS 2 桥接指南', link: '/guide/ros2-bridge' }
              ]
            }
          ]
        },
        outline: { label: '本页目录', level: [2, 3] },
        docFooter: { prev: '上一页', next: '下一页' },
        lastUpdated: { text: '最后更新' },
        returnToTopLabel: '回到顶部',
        footer: {
          message: '基于 MIT 协议开源发布',
          copyright: 'Copyright © 2025-present Galileo Robotics'
        }
      }
    },

    en: {
      label: 'English',
      lang: 'en-US',
      link: '/en/',
      title: 'Galileo Motion SDK',
      description: 'Official high-level motion control and state telemetry SDK (C++ / ROS 2 / Android) for Galileo robots',
      themeConfig: {
        nav: [
          { text: 'Guide', link: '/en/guide/getting-started' },
          { text: 'API Reference', link: '/en/api/cpp-sport-client' },
          { text: 'Policies & Errors', link: '/en/api/policies-and-errors' },
          { text: 'v1.6.5', link: 'https://github.com/GalileoRoboticsHQ/galileo-motion-sdk/releases/tag/v1.6.5' }
        ],
        sidebar: {
          '/en/guide/': [
            {
              text: 'Guide',
              items: [
                { text: 'Getting Started', link: '/en/guide/getting-started' },
                { text: 'Architecture, Arbitration & Heartbeat', link: '/en/guide/architecture' },
                { text: 'ROS 2 Bridge Guide', link: '/en/guide/ros2-bridge' }
              ]
            },
            {
              text: 'API Reference',
              items: [
                { text: 'C++ SportClient', link: '/en/api/cpp-sport-client' },
                { text: 'C++ RobotStateClient', link: '/en/api/cpp-robot-state-client' },
                { text: 'Android Java SDK', link: '/en/api/android-sdk' },
                { text: 'Data Models', link: '/en/api/data-models' },
                { text: 'Models, Policies, Errors & Changelog', link: '/en/api/policies-and-errors' }
              ]
            }
          ],
          '/en/api/': [
            {
              text: 'API Reference',
              items: [
                { text: 'C++ SportClient (Motion Control)', link: '/en/api/cpp-sport-client' },
                { text: 'C++ RobotStateClient (Telemetry)', link: '/en/api/cpp-robot-state-client' },
                { text: 'Android Java SDK', link: '/en/api/android-sdk' },
                { text: 'Data Models (LCM / Java)', link: '/en/api/data-models' },
                { text: 'Models, Policies, Errors & Changelog', link: '/en/api/policies-and-errors' }
              ]
            },
            {
              text: 'Guide',
              items: [
                { text: 'Getting Started', link: '/en/guide/getting-started' },
                { text: 'Architecture, Arbitration & Heartbeat', link: '/en/guide/architecture' },
                { text: 'ROS 2 Bridge Guide', link: '/en/guide/ros2-bridge' }
              ]
            }
          ]
        },
        outline: { label: 'On this page', level: [2, 3] },
        footer: {
          message: 'Released under the MIT License.',
          copyright: 'Copyright © 2025-present Galileo Robotics'
        }
      }
    }
  }
})
