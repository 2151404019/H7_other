#include "stm32h7xx.h"
#include "lan8720a.h"

#define TXD0_GPIO					GPIO_PIN_13
#define TXD0_PORT					GPIOG
#define TXD1_GPIO					GPIO_PIN_14
#define TXD1_PORT					GPIOG
#define TX_EN_GPIO				GPIO_PIN_11
#define TX_EN_PORT				GPIOB

#define RXD0_GPIO					GPIO_PIN_4
#define RXD0_PORT					GPIOC
#define RXD1_GPIO					GPIO_PIN_5
#define RXD1_PORT					GPIOC
#define RX_CRS_GPIO				GPIO_PIN_7
#define RX_CRS_PORT				GPIOA

#define ETH_REF_CLK_GPIO	GPIO_PIN_1
#define ETH_REF_CLK_PORT	GPIOA

#define MDIO_GPIO					GPIO_PIN_2
#define MDIO_PORT					GPIOA
#define MDC_GPIO					GPIO_PIN_1
#define MDC_PORT					GPIOC

#define ETH_RST_GPIO			GPIO_PIN_5
#define ETH_RST_PORT			GPIOF

#define ETH_Delay(ms)			HAL_Delay(ms)

void Eth_IO_Init()
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	
	GPIO_InitStructure.Pin = TXD0_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(TXD0_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = TXD1_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(TXD1_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = TX_EN_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(TX_EN_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = RXD0_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(RXD0_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = RXD1_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(RXD1_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = RX_CRS_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(RX_CRS_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = ETH_REF_CLK_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(ETH_REF_CLK_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = MDIO_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(MDIO_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = MDC_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	HAL_GPIO_Init(MDC_PORT, &GPIO_InitStructure);
	
	GPIO_InitStructure.Pin = ETH_RST_GPIO;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(ETH_RST_PORT, &GPIO_InitStructure);
}

HAL_StatusTypeDef LAN8720_Init(ETH_HandleTypeDef *heth)
{
	uint32_t phyreg = 0;
	uint32_t Time_out = 0;
	
	if(HAL_ETH_WritePHYRegister(heth, LAN8720A_PHY_ADDRESS, PHY_BCR, PHY_RESET) != HAL_OK)
		return HAL_ERROR;
	ETH_Delay(PHY_RESET_DELAY);
	
	if(HAL_ETH_WritePHYRegister(heth, LAN8720A_PHY_ADDRESS, PHY_BCR, PHY_AUTONEGOTIATION) != HAL_OK)
		return HAL_ERROR;
	ETH_Delay(0xfff);
	
	do
	{
		HAL_ETH_ReadPHYRegister(heth, LAN8720A_PHY_ADDRESS, PHY_BSR, &phyreg);
		Time_out++;
		if(Time_out > PHY_READ_TO)
			return HAL_TIMEOUT;
	}while(((phyreg & PHY_AUTONEGO_COMPLETE) != PHY_AUTONEGO_COMPLETE));
	
	return HAL_OK;
}

uint32_t LAN8720_GetLinkState(ETH_HandleTypeDef *heth)
{
	uint32_t phyreg = 0;
	
	if(HAL_ETH_ReadPHYRegister(heth, LAN8720A_PHY_ADDRESS, PHY_SR, &phyreg) == HAL_OK)
		return phyreg;
	
	return 0;
}