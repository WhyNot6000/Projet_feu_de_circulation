class LED{
    public:
        LED(int pin);
        void allumer(); //On
        void eteindre(); //Off
        void getState(); //Lire Led
    private:
        int _pin;
};
