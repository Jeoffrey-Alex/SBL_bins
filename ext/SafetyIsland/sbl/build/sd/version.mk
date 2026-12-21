# USE_SDK_VERSION: Flag to indicate whether use SDK version for software version
# Possible values: TRUE: use the SDK version
# Possible values: FALSE: use the customized version
USE_SDK_VERSION := TRUE

ifeq ($(USE_SDK_VERSION), TRUE)
PRODUCT_SW_VERSION := $(shell $(TOP_BUILD_PATH)/scripts/parse_sdk_version.sh "$(SDK_VERSION)")
else
SW_VERSION_MAJOR=0
SW_VERSION_MINOR=1
SW_VERSION_PATCH=0
SW_VERSION_P=0
PRODUCT_SW_VERSION=$(shell echo $$(( $(SW_VERSION_MAJOR) << 24 | $(SW_VERSION_MINOR) << 16 | $(SW_VERSION_PATCH) << 8 | $(SW_VERSION_P) )))
endif
