# Banana Bot

This is team Banana Men's code repository for the _PEO Ottawa Chapters Robotics Competition_. It includes two parts:

- **[Banana Bot](#banana-bot):** The core firmware
- **[Banana Post](#banana-post):** The desktop client

## Banana Bot

![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white) ![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?logo=platformio&logoColor=white) ![Python](https://img.shields.io/badge/Python-3776AB?style=flat&logo=python&logoColor=white)

A small-scale tank operating on the Arduino framework that runs on an _ESP32-WROVER-DEV_ and includes a command scheduler, autonomous, teleop and idle phases, motor and sensor drivers, and a network service that hosts an embedded React dashboard aswell as websocket connections.

### Design Philosophy

**Declarative over iterative logic.**

The core firmware deployed onto Banana Bot operates on the _Command Design Pattern_ (as seen in other areas such as _FIRST Robotics Competition's Command-Based Programming_ and _Amazon SQS_).

_WIP_

## Banana Post

<img src="https://img.shields.io/badge/Rust-000000?logo=rust&amp;logoColor=white" alt="Rust" align="absmiddle"> <img src="https://img.shields.io/badge/Dioxus-000000?logo=data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABwAAAAcCAYAAAByDd%2BUAAAF20lEQVRIDb1WaWxUVRT%2B7ttmLW2npbR0Y6ksRQspkDbGplYhBsMiIWzSSsDYxkRNJPFHY6KJAf%2BYkBBDDWj8AWURrGAMkBAFFVBiq2GxVqAUOqVUu1BoZ5iZ996867nTYmbpDP7ytvPm3Xu/8745533nnAv8z4PF8O1pc8KlbYIi2xAOA7IKmPpx1M6/E4NLMumpm1YxSWOLfYYFmywhELZ6C/d1H4uGK9ETqJILirITDrcbFhEqRAjrOl3%2BE2GmGl7n0tRtEpNglxmMAPuBbFMQsgejgO0v6MEShE2AW8ho%2B2594bzyYqj22GjE/FL6WYTe1TtauXpyADmqCR7Z5944GGI93FITxKH2W5DlcUJy0jK3qqq21dK0eNuYOeMcTX0e3NVHsWP6EBj9WWBdMSCaxBKKXW61QZKXRoCWiZHiOXpItZ1mesiIrCW5ZKrcU%2BkxqmsyArDIPQoOOOOt8fDEMB28Ug3VdpZEM7anaGHYJ9Vgec65eOPoOX8tv9Fg6oejBqdwMpgcd0O69WTxQe9wNC7Rw%2Bt//ozZpb9Csy%2BCoYNsZaX/9u7Zi589IZkhspWi7SP3pA/5A69vy7rJPmSrYThowWfyo/FkApzooVhtbn8ZTscBEo%2BYgTzG1LNfIPfc1%2BA2x9gaXYUwQmEO%2Bofw7KMZg1iV7UfQkny6gUX5zbeu/Qsev0n0UGx0tn%2BJWaWvwu58LkJq6uirWg2uh37MuXD8uKW5SEESDM7DG3N8DVmaVSITfeWkIGRJgm7ynfnNtxPIxKMn9lDsHL46F5J6HkzyRFJEkoWnA3A6N%2BOFnFMCEtxauI1L0g7Kc7vwViIyv8kvDvn9S%2BcdHfAJTPxITiiQB39fA1U7TJJTYJHsZCLlCKWZxhv931TP0B1pjSGhSPpo9N5Mi/eGwtJzBfu6RLGYcNATUoyWpg6sbhiiErcMjFFiUfVhTLFkZaWp2KoqBi6Bkf5VRRbvccBv8DVF%2B29fSvFEpCYUli1NrXipfgCao4Z8UYWnFrl5PnshbjrzsGToNzjNQM9DjrVF%2B70/pSITe48nFKivPmlbWTHL/ndaXnVQshMveUqfjsw5uJBVZiAYrF3SdO6MgD5upH6H49Z3Xilang197/dZC/Lq5zfC6yoAwiInaSg2urArCN7fiNryPyJrKS6PJezdPH2lXcYBArplI4ib7gK8tfBdnM8sA2geGRqRmmYXLH05NjzVkYIvRVqQVW9t8dN2TTpJZOkGFUiJdGOzdN5pm7q9fMmhMqjyKoQC46QUakPvgG49j7rSvmSkiXVqHOndUDhVVVgzqT2dCyUS0sZ4wJLlhvK9re/BPXM95WcLlcAxC1GVNNtcai%2Bf40h70tYyoWgorVhgoWevW2VVD6hH9OgKRi0ZV33anqrLhYefKCyaknu6KT39xqW2kWnznrHcGZMjKSN6qN1ZAl2/R%2Bq%2BOJGXE77DnrriF12qdEKmBNjVm4FD/WnUwSN10yCPxTEgMljYtIw0D%2Buqa2QhTy4JiQhFRbKse5SY5dhU2v0I%2B%2Bg7IaRH1lKay%2BwdejDRAXnUnTxqeFgP83aJ4QblA4li7MNl9Zp2v78j98yRDiKhfiuMKGXsDg8k3vCIJPo7wUNxEHIouEAakVXG4aSiRqVrhf2z7pPRhgn3LV17SIL1kWIvU08wjW6ER8tQWzkSjU3oFlSlltEBSA5QB/1l1I52v/awZcC1oKy8YFa0Ycw9nQzuHfsYvSvqqQaRDyK0qloM5qok3OlobAIhWVSIUAYshu1eDwlGdWdo0g469SUfXEFW52UMDvUhmJ0/FlZxxAzpFWSUnPDGmyU2acScYRKjXeLYkONDS7%2Brtd9gPcnZxnakgAnJ96AcU4qnRd6jWJYwM94uxkPXoJTGbMi1kdAUUsjrBT405A2/r3x651S84YTz4jl0pnW9TY1R5CSFyV8Uj4sh9N4f1F3p7t1yyHKKUxcjw5COznijpPPh/m/hH5WhU5fUKKRGiFQdO/4BUkw%2B/Xwm5ksAAAAASUVORK5CYII%3D" alt="Dioxus" align="absmiddle">

A desktop client, with panels for the camera feed, robot controls, board status, network connection and settings.

_WIP_
