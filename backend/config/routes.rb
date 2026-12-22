Rails.application.routes.draw do
  namespace :api do
    namespace :v1 do
      resources :diretorias, only: [:index, :show, :create, :update, :destroy]
      resources :colaboradores, only: [:index, :show, :create, :update, :destroy]
      resources :clientes, only: [:index, :show, :create, :update, :destroy]
      resources :projetos do
        member do
          patch :aprovar
          patch :reprovar
          patch :iniciar
          patch :concluir
          post :alocar_prestador
        end
        resources :contratos, only: [:index, :show, :create, :update]
        resources :financeiros, only: [:index, :show, :create, :update]
      end
      resources :area_atuacoes, only: [:index, :show, :create, :update, :destroy]
      resources :prospeccoes do
        member do
          post :analisar
          post :rastrear
          post :converter
          post :perder
        end
      end

      # Lançamentos e contratos sem vínculo obrigatório de rota
      # (infraestrutura, eventos). O mesmo controller atende às rotas aninhadas.
      resources :financeiros, only: [:index, :show, :create, :update]
      resources :contratos, only: [:index, :show, :create, :update]

      resources :prestador_servicos, only: [:index, :show, :create, :update, :destroy]

      get 'dashboard', to: 'dashboard#index'
      get 'graficos', to: 'graficos#index'
      get 'inteligencia', to: 'inteligencia#index'

      get 'auth/me', to: 'auth#me'
      put 'auth/perfil', to: 'auth#perfil'
      post 'auth/login', to: 'auth#login'
      post 'auth/criar_conta', to: 'auth#criar_conta'
    end
  end

  get "up" => "rails/health#show", as: :rails_health_check
end
