document.addEventListener("DOMContentLoaded",function() {
//Tout notre code ecrit ici
//Executer seulement lorsque le DOM est completement chargé


//Selectioner les boutons
const boutons = document.querySelectorAll("button");

//Afficher dans la console

console.log("fait par nous", boutons);
boutons.forEach(boutonSelectionner=>{
    let led1State=false
    let led2State=false
    let data={}
    //Cliquer sur le bouton
    boutonSelectionner.addEventListener("click",function(){
    
        //Creation de la donnee a envoyr sous forme d'objet
        const id=boutonSelectionner.id;
        if(id==="allumer"){
            led1State=!led1State
            data={led:led1State};
        }else{
            led2State=!led2State
            data={led2:led2State};
        }

        //Envoi de la requete POST
        let url=id=="allumer"?"/led-control":"/led2-control"

        console.log("url" ,url,id)
        
        fetch(url,{
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(data)
        })
        .then(response => response.json())
        .then(data =>{
            //Recuperer l'élement html pour afficher le message de retour
            const span= document.querySelector("span")
            span.textContent = data.led==="ON"? "La DEL est allumée" : "La DEL est éteinte"

            //Couler de fond du span selon l'état de la DEL
            span.style.backgroundColor=data.led==="ON"? "green": "red"
        })
    })

})


})
